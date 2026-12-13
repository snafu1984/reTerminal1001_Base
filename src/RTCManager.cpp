#include "RTCManager.h"

#include <Wire.h>
#include <sys/time.h>
#include <esp_sntp.h>

#include "Logger.h"
#include "ProjectConfig.h"

namespace {

    constexpr uint8_t REG_CONTROL1 = 0x00;
    constexpr uint8_t REG_CONTROL2 = 0x01;
    constexpr uint8_t REG_SECONDS = 0x02;
    constexpr uint8_t REG_CLKOUT = 0x0D;

    constexpr uint8_t CONTROL1_STOP = 0x20;
    constexpr uint8_t SECONDS_VL = 0x80;

    // The PCF8563 stores a two-digit year. This implementation uses 2000-2099.
    constexpr time_t MIN_VALID_EPOCH = 1704067200; // 2024-01-01 00:00:00 UTC

    bool initialized = false;
    bool rtcAvailable = false;
    bool ntpStarted = false;
    bool ntpSynced = false;
    volatile bool ntpSyncPending = false;

    uint8_t bcdToDecimal(uint8_t value) {
        return static_cast<uint8_t>(((value >> 4) * 10) + (value & 0x0F));
    }

    uint8_t decimalToBcd(uint8_t value) {
        return static_cast<uint8_t>(((value / 10) << 4) | (value % 10));
    }

    bool writeRegister(uint8_t reg, uint8_t value) {
        Wire.beginTransmission(ProjectConfig::rtcI2cAddress);
        Wire.write(reg);
        Wire.write(value);
        return Wire.endTransmission() == 0;
    }

    bool readRegisters(uint8_t firstRegister, uint8_t* buffer, size_t length) {
        Wire.beginTransmission(ProjectConfig::rtcI2cAddress);
        Wire.write(firstRegister);

        if (Wire.endTransmission(false) != 0) {
            return false;
        }

        const size_t received = Wire.requestFrom(
            static_cast<uint8_t>(ProjectConfig::rtcI2cAddress),
            static_cast<uint8_t>(length)
        );

        if (received != length) {
            while (Wire.available()) {
                Wire.read();
            }
            return false;
        }

        for (size_t i = 0; i < length; ++i) {
            buffer[i] = static_cast<uint8_t>(Wire.read());
        }

        return true;
    }

    bool isLeapYear(int year) {
        return ((year % 4) == 0 && (year % 100) != 0) ||
               ((year % 400) == 0);
    }

    uint8_t daysInMonth(int year, uint8_t month) {
        static constexpr uint8_t days[] = {
            31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
        };

        if (month == 2 && isLeapYear(year)) {
            return 29;
        }

        return (month >= 1 && month <= 12) ? days[month - 1] : 0;
    }

    // Gregorian calendar conversion without depending on local timezone rules.
    int64_t daysFromCivil(int year, unsigned month, unsigned day) {
        year -= month <= 2;
        const int era = (year >= 0 ? year : year - 399) / 400;
        const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
        const unsigned adjustedMonth = month > 2 ? month - 3 : month + 9;
        const unsigned dayOfYear =
            (153 * adjustedMonth + 2) / 5 + day - 1;
        const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4
                                  - yearOfEra / 100 + dayOfYear;
        return static_cast<int64_t>(era) * 146097 + dayOfEra - 719468;
    }

    void onNtpTimeSync(struct timeval* timeValue) {
        (void)timeValue;
        ntpSyncPending = true;
    }

    bool readRtcTime(time_t& epoch) {
        uint8_t registers[7] = {};

        if (!readRegisters(REG_SECONDS, registers, sizeof(registers))) {
            LOG_WARNING("RTC", "Could not read PCF8563 time registers");
            return false;
        }

        // VL=1 means the chip cannot guarantee the integrity of its time data.
        if ((registers[0] & SECONDS_VL) != 0) {
            LOG_WARNING(
                "RTC",
                "PCF8563 voltage-low flag is set; RTC time is invalid"
            );
            return false;
        }

        const uint8_t second = bcdToDecimal(registers[0] & 0x7F);
        const uint8_t minute = bcdToDecimal(registers[1] & 0x7F);
        const uint8_t hour = bcdToDecimal(registers[2] & 0x3F);
        const uint8_t day = bcdToDecimal(registers[3] & 0x3F);
        const uint8_t month = bcdToDecimal(registers[5] & 0x1F);
        const uint16_t year = 2000 + bcdToDecimal(registers[6]);

        if (second > 59 || minute > 59 || hour > 23 ||
            month < 1 || month > 12 || day < 1 ||
            day > daysInMonth(year, month)) {
            LOG_WARNING("RTC", "PCF8563 contains an invalid calendar value");
            return false;
        }

        const int64_t days = daysFromCivil(year, month, day);
        epoch = static_cast<time_t>(
            days * 86400LL + hour * 3600L + minute * 60L + second
        );

        if (epoch < MIN_VALID_EPOCH) {
            LOG_WARNING("RTC", "RTC date is older than the accepted validity range");
            return false;
        }

        return true;
    }

    bool writeRtcTime(time_t epoch) {
        if (!rtcAvailable || epoch < MIN_VALID_EPOCH) {
            return false;
        }

        struct tm utcTime = {};
        if (gmtime_r(&epoch, &utcTime) == nullptr) {
            return false;
        }

        if (utcTime.tm_year < 100 || utcTime.tm_year > 199) {
            LOG_ERROR("RTC", "Year is outside the PCF8563 2000-2099 range");
            return false;
        }

        const uint8_t values[7] = {
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_sec)),
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_min)),
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_hour)),
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_mday)),
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_wday)),
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_mon + 1)),
            decimalToBcd(static_cast<uint8_t>(utcTime.tm_year - 100))
        };

        Wire.beginTransmission(ProjectConfig::rtcI2cAddress);
        Wire.write(REG_SECONDS);
        Wire.write(values, sizeof(values));

        if (Wire.endTransmission() != 0) {
            LOG_ERROR("RTC", "Failed to write time to PCF8563");
            return false;
        }

        LOG_INFO(
            "RTC",
            "RTC updated from NTP: %04d-%02d-%02d %02d:%02d:%02d UTC",
            utcTime.tm_year + 1900,
            utcTime.tm_mon + 1,
            utcTime.tm_mday,
            utcTime.tm_hour,
            utcTime.tm_min,
            utcTime.tm_sec
        );

        return true;
    }

    bool prepareRtc() {
        // Start the oscillator and clear control/alarm flags.
        uint8_t control1 = 0;
        if (!readRegisters(REG_CONTROL1, &control1, 1)) {
            return false;
        }

        if (!writeRegister(REG_CONTROL1, control1 & ~CONTROL1_STOP)) {
            return false;
        }

        if (!writeRegister(REG_CONTROL2, 0x00)) {
            return false;
        }

        // Disable CLKOUT; the firmware does not use this output.
        if (!writeRegister(REG_CLKOUT, 0x00)) {
            return false;
        }

        return true;
    }

    void startNtp() {
        if (ntpStarted) {
            return;
        }

        sntp_set_time_sync_notification_cb(onNtpTimeSync);
        configTzTime(
            ProjectConfig::timezone,
            ProjectConfig::ntpServer1,
            ProjectConfig::ntpServer2,
            ProjectConfig::ntpServer3
        );

        // Keep the configured local timezone active for localtime_r().
        // NTP and the hardware RTC continue to use UTC Unix time.
        setenv("TZ", ProjectConfig::timezone, 1);
        tzset();

        ntpStarted = true;
        LOG_INFO(
            "RTC",
            "NTP synchronization started (%s); timezone=%s",
            ProjectConfig::ntpServer1,
            ProjectConfig::timezone
        );
    }

} // anonymous namespace

namespace RTCManager {

    bool begin() {
        if (initialized) {
            return rtcAvailable;
        }

        // Apply the configured local timezone. The hardware RTC and Unix time
        // remain UTC; localtime_r() applies the configured offset and DST rules.
        setenv("TZ", CONFIG_TIMEZONE, 1);
        tzset();

        LOG_INFO(
            "RTC",
            "Initializing PCF8563 on SDA GPIO%u / SCL GPIO%u",
            ProjectConfig::rtcSdaPin,
            ProjectConfig::rtcSclPin
        );

        if (!Wire.begin(ProjectConfig::rtcSdaPin, ProjectConfig::rtcSclPin)) {
            LOG_ERROR("RTC", "Could not initialize I2C bus");
            initialized = true;
            return false;
        }

        Wire.setClock(100000);

        Wire.beginTransmission(ProjectConfig::rtcI2cAddress);
        if (Wire.endTransmission() != 0) {
            LOG_ERROR(
                "RTC",
                "PCF8563 not found at I2C address 0x%02X",
                ProjectConfig::rtcI2cAddress
            );
            initialized = true;
            return false;
        }

        rtcAvailable = true;
        LOG_INFO("RTC", "PCF8563 detected at address 0x%02X", ProjectConfig::rtcI2cAddress);

        if (!prepareRtc()) {
            LOG_WARNING("RTC", "RTC control register initialization was incomplete");
        }

        time_t rtcEpoch = 0;
        if (readRtcTime(rtcEpoch)) {
            struct timeval timeValue = {};
            timeValue.tv_sec = rtcEpoch;

            if (settimeofday(&timeValue, nullptr) == 0) {
                LOG_INFO("RTC", "System clock restored from hardware RTC");
            } else {
                LOG_ERROR("RTC", "Could not restore system clock from RTC");
            }
        } else {
            LOG_WARNING("RTC", "No valid RTC time available; waiting for NTP");
        }

        initialized = true;
        return true;
    }

    void loop(bool wifiConnected) {
        if (!initialized) {
            return;
        }

        if (wifiConnected) {
            startNtp();
        }

        if (ntpSyncPending) {
            ntpSyncPending = false;

            const time_t now = time(nullptr);
            if (now >= MIN_VALID_EPOCH) {
                ntpSynced = true;

                if (rtcAvailable && writeRtcTime(now)) {
                    LOG_INFO(
                        "RTC",
                        "NTP synchronization completed; hardware RTC is up to date"
                    );
                } else if (!rtcAvailable) {
                    LOG_WARNING(
                        "RTC",
                        "NTP synchronization completed; no hardware RTC is available"
                    );
                } else {
                    LOG_WARNING(
                        "RTC",
                        "NTP synchronization completed, but writing the RTC failed"
                    );
                }

                struct tm localTime = {};
                if (getLocalTime(localTime)) {
                    char timezoneName[8] = {};
                    strftime(timezoneName, sizeof(timezoneName), "%Z", &localTime);
                    LOG_INFO(
                        "RTC",
                        "Local time: %04d-%02d-%02d %02d:%02d:%02d %s",
                        localTime.tm_year + 1900,
                        localTime.tm_mon + 1,
                        localTime.tm_mday,
                        localTime.tm_hour,
                        localTime.tm_min,
                        localTime.tm_sec,
                        timezoneName
                    );
                }
            } else {
                LOG_WARNING("RTC", "NTP callback received without a valid system time");
            }
        }
    }

    bool isRtcAvailable() {
        return rtcAvailable;
    }

    bool isTimeValid() {
        return time(nullptr) >= MIN_VALID_EPOCH;
    }

    bool isNtpSynced() {
        return ntpSynced;
    }

    time_t getUnixTime() {
        return isTimeValid() ? time(nullptr) : 0;
    }

    bool getUtcTime(struct tm& utcTime) {
        const time_t now = getUnixTime();
        if (now == 0) {
            return false;
        }

        return gmtime_r(&now, &utcTime) != nullptr;
    }

    bool getLocalTime(struct tm& localTime) {
        const time_t now = getUnixTime();
        if (now == 0) {
            return false;
        }

        return localtime_r(&now, &localTime) != nullptr;
    }

} // namespace RTCManager
