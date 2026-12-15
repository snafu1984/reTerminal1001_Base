#pragma once

/*
 * ProjectConfig.h - typed access to project settings
 *
 * This header provides a small, namespaced interface to values defined in
 * config.h. Application modules should prefer these constants over directly
 * including or repeatedly referencing preprocessor macros.
 *
 * Keep this file free of hardware-driver includes so it remains suitable for
 * host-side checks and hardware-independent application code.
 */

#include "config.h"
#include <Arduino.h>

namespace ProjectConfig {

    // -------------------------------------------------------------------------
    // Project metadata
    // -------------------------------------------------------------------------

    inline constexpr const char* name = APP_NAME;
    inline constexpr const char* version = APP_VERSION;
    inline constexpr uint32_t startupDelayMs = CONFIG_STARTUP_DELAY_MS;

    // -------------------------------------------------------------------------
    // Display geometry
    // -------------------------------------------------------------------------

    inline constexpr uint16_t displayWidth = CONFIG_DISPLAY_WIDTH;
    inline constexpr uint16_t displayHeight = CONFIG_DISPLAY_HEIGHT;
    inline constexpr bool displayLandscape = CONFIG_DISPLAY_LANDSCAPE;

    // -------------------------------------------------------------------------
    // Button assignments and interaction timings
    // -------------------------------------------------------------------------

    inline constexpr uint8_t key0Pin = CONFIG_BUTTON_KEY0_PIN;
    inline constexpr uint8_t key1Pin = CONFIG_BUTTON_KEY1_PIN;
    inline constexpr uint8_t key2Pin = CONFIG_BUTTON_KEY2_PIN;

    inline constexpr uint16_t buttonDebounceMs =
        CONFIG_BUTTON_DEBOUNCE_MS;
    inline constexpr uint16_t buttonLongPressMs =
        CONFIG_BUTTON_LONG_PRESS_MS;

    // -------------------------------------------------------------------------
    // Logging
    // -------------------------------------------------------------------------

    inline constexpr bool serialDebugEnabled = CONFIG_SERIAL_DEBUG;
    inline constexpr uint32_t serialBaud = CONFIG_SERIAL_BAUD;
    inline constexpr uint8_t logLevel = CONFIG_LOG_LEVEL;

    // -------------------------------------------------------------------------
    // Network and storage policy
    // -------------------------------------------------------------------------

    inline constexpr uint8_t wifiStartMode = CONFIG_WIFI_START_MODE;
    inline constexpr bool otaEnabled = CONFIG_OTA_ENABLED;
    inline constexpr uint16_t otaPort = CONFIG_OTA_PORT;
    inline constexpr const char* otaHostname = CONFIG_OTA_HOSTNAME;
    inline constexpr const char* otaPassword = CONFIG_OTA_PASSWORD;
    inline constexpr bool littleFsEnabled = CONFIG_USE_LITTLEFS;

    // -------------------------------------------------------------------------
    // Real-time clock and NTP
    // -------------------------------------------------------------------------

    inline constexpr bool rtcEnabled = CONFIG_RTC_ENABLED;
    inline constexpr uint8_t rtcSdaPin = CONFIG_RTC_SDA_PIN;
    inline constexpr uint8_t rtcSclPin = CONFIG_RTC_SCL_PIN;
    inline constexpr uint8_t rtcI2cAddress = CONFIG_RTC_I2C_ADDRESS;
    inline constexpr const char* timezone = CONFIG_TIMEZONE;
    inline constexpr const char* ntpServer1 = CONFIG_NTP_SERVER_1;
    inline constexpr const char* ntpServer2 = CONFIG_NTP_SERVER_2;
    inline constexpr const char* ntpServer3 = CONFIG_NTP_SERVER_3;

    // -------------------------------------------------------------------------
    // Power management
    // -------------------------------------------------------------------------

    inline constexpr bool powerManagerEnabled =
        CONFIG_POWER_MANAGER_ENABLED;
    inline constexpr bool lightSleepEnabled = CONFIG_LIGHT_SLEEP_ENABLED;
    inline constexpr uint32_t lightSleepIdleTimeoutMs =
        CONFIG_LIGHT_SLEEP_IDLE_TIMEOUT_MS;
    inline constexpr bool lightSleepWakeKey0 = CONFIG_LIGHT_SLEEP_WAKEUP_KEY0;
    inline constexpr bool lightSleepWakeKey1 = CONFIG_LIGHT_SLEEP_WAKEUP_KEY1;
    inline constexpr bool lightSleepWakeKey2 = CONFIG_LIGHT_SLEEP_WAKEUP_KEY2;
    inline constexpr bool deepSleepEnabled = CONFIG_DEEP_SLEEP_ENABLED;
    inline constexpr uint8_t deepSleepTriggerPin =
        CONFIG_DEEP_SLEEP_TRIGGER_PIN;
    inline constexpr uint32_t deepSleepTriggerHoldMs =
        CONFIG_DEEP_SLEEP_TRIGGER_HOLD_MS;
    inline constexpr uint8_t deepSleepWakeupPin =
        CONFIG_DEEP_SLEEP_WAKEUP_PIN;
    inline constexpr bool deepSleepTimerEnabled =
        CONFIG_DEEP_SLEEP_TIMER_ENABLED;
    inline constexpr uint32_t deepSleepDurationSec =
        CONFIG_DEEP_SLEEP_DURATION_SEC;

    // -------------------------------------------------------------------------
    // Battery monitoring
    // -------------------------------------------------------------------------

    inline constexpr bool batteryMonitorEnabled =
        CONFIG_BATTERY_MONITOR_ENABLED;
    inline constexpr uint8_t batteryEnablePin = CONFIG_BATTERY_ENABLE_PIN;
    inline constexpr uint8_t batteryAdcPin = CONFIG_BATTERY_ADC_PIN;
    inline constexpr uint8_t batterySampleCount = CONFIG_BATTERY_SAMPLE_COUNT;
    inline constexpr uint16_t batterySampleIntervalMs =
        CONFIG_BATTERY_SAMPLE_INTERVAL_MS;
    inline constexpr uint16_t batterySettleTimeMs =
        CONFIG_BATTERY_SETTLE_TIME_MS;
    inline constexpr uint32_t batteryUpdateIntervalMs =
        CONFIG_BATTERY_UPDATE_INTERVAL_MS;
    inline constexpr float batteryDividerMultiplier =
        CONFIG_BATTERY_DIVIDER_MULTIPLIER;

} // namespace ProjectConfig
