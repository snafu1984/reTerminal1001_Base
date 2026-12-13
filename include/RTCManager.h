#pragma once

#include <Arduino.h>
#include <time.h>

/**
 * @brief Manages the onboard PCF8563 RTC and NTP synchronization.
 *
 * The RTC stores UTC. On boot, a valid RTC value initializes the ESP32 system
 * clock. Once Wi-Fi is connected, SNTP synchronizes the system clock and the
 * resulting time is written back to the hardware RTC.
 */
namespace RTCManager {

    /** Initialize I2C, detect the RTC and restore system time when possible. */
    bool begin();

    /** Start NTP synchronization when Wi-Fi is connected and handle sync events. */
    void loop(bool wifiConnected);

    /** Return true when the PCF8563 was detected on the I2C bus. */
    bool isRtcAvailable();

    /** Return true when the system clock contains a plausible date. */
    bool isTimeValid();

    /** Return true after at least one successful NTP synchronization. */
    bool isNtpSynced();

    /** Return the current Unix timestamp (UTC), or 0 when not valid. */
    time_t getUnixTime();

    /** Copy the current UTC date/time into the supplied tm structure. */
    bool getUtcTime(struct tm& utcTime);

    /** Copy the current local date/time, including automatic DST, into tm. */
    bool getLocalTime(struct tm& localTime);

} // namespace RTCManager
