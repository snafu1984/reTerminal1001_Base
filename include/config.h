#pragma once

/*
 * reTerminal1001_Base - user-adjustable project configuration
 *
 * This file collects application-wide settings in one place. Keep hardware-
 * independent options here where possible. Hardware-specific implementation
 * details belong in the corresponding manager modules.
 *
 * Do not store passwords, API keys, or other credentials in this file.
 * Use a separate, Git-ignored secrets file when credentials are introduced.
 */

// -----------------------------------------------------------------------------
// Project metadata
// -----------------------------------------------------------------------------

// Human-readable project name and semantic version.
// Update APP_VERSION when preparing a release.
#define APP_NAME                 "reTerminal1001_Base"
#define APP_VERSION              "0.8.0"

// -----------------------------------------------------------------------------
// Serial logging
// -----------------------------------------------------------------------------

// Master switch for serial diagnostic output.
// Set to 0 to compile out project-level serial logging.
#define CONFIG_SERIAL_DEBUG      1

// Baud rate used by the USB serial monitor.
#define CONFIG_SERIAL_BAUD       115200

// Hardware UART pins connected to the onboard USB-to-UART bridge.
#define CONFIG_SERIAL_RX_PIN    44
#define CONFIG_SERIAL_TX_PIN    43

// Available logging levels used by the centralized Logger module.
#define LOG_LEVEL_NONE           0
#define LOG_LEVEL_ERROR          1
#define LOG_LEVEL_WARNING        2
#define LOG_LEVEL_INFO           3
#define LOG_LEVEL_DEBUG          4

// Default verbosity for development builds.
#ifndef CONFIG_LOG_LEVEL
#define CONFIG_LOG_LEVEL         LOG_LEVEL_DEBUG
#endif

// Optional startup delay for debugging.
// Set to 0 for normal operation.
#ifndef CONFIG_STARTUP_DELAY_MS
#define CONFIG_STARTUP_DELAY_MS 5000
#endif

// -----------------------------------------------------------------------------
// Wi-Fi startup policy
// -----------------------------------------------------------------------------

// Select how the Wi-Fi subsystem should behave during application startup.
//
// WIFI_START_DISABLED:
//   Wi-Fi remains disabled after boot. An application may enable it later.
//
// WIFI_START_ENABLED:
//   The application should attempt to connect during startup.
//
// WIFI_START_ON_DEMAND:
//   Wi-Fi is only enabled when explicitly requested by the application.
#define WIFI_START_DISABLED      0
#define WIFI_START_ENABLED       1
#define WIFI_START_ON_DEMAND     2

// Default to Wi-Fi disabled. This keeps the base project usable without a
// network connection and avoids unnecessary power consumption.
#ifndef CONFIG_WIFI_START_MODE
#define CONFIG_WIFI_START_MODE   WIFI_START_ON_DEMAND
#endif

// Wi-Fi configuration
#define CONFIG_WIFI_AP_SSID "snafu-reTerminal-Setup"

// Change this password before deploying the device.
// Use an empty string ("") to create an open access point.
// WPA2 passwords must contain at least 8 characters.
#define CONFIG_WIFI_AP_PASSWORD ""

#define CONFIG_WIFI_CONNECT_TIMEOUT_MS 15000

// -----------------------------------------------------------------------------
// OTA (Over-The-Air) update defaults
// -----------------------------------------------------------------------------

// Enable or disable the ArduinoOTA service.
#ifndef CONFIG_OTA_ENABLED
#define CONFIG_OTA_ENABLED       1
#endif

// Default OTA port. Keep this in sync with the PlatformIO OTA environment.
#ifndef CONFIG_OTA_PORT
#define CONFIG_OTA_PORT          3232
#endif

#ifndef CONFIG_OTA_HOSTNAME
#define CONFIG_OTA_HOSTNAME "reterminal1001"
#endif

// OTA authentication password.
// The actual value is supplied by PlatformIO through build_flags.
#ifndef CONFIG_OTA_PASSWORD
#define CONFIG_OTA_PASSWORD ""
#endif

// -----------------------------------------------------------------------------
// Display geometry
// -----------------------------------------------------------------------------

// The E1001 display resolution in landscape orientation.
#define CONFIG_DISPLAY_WIDTH    800
#define CONFIG_DISPLAY_HEIGHT   480
#define CONFIG_DISPLAY_LANDSCAPE 1

// -----------------------------------------------------------------------------
// Hardware button configuration
// -----------------------------------------------------------------------------

// GPIO assignments for the E1001 hardware buttons, verified against the
// Seeed Studio E1001 hardware documentation.
#define CONFIG_BUTTON_KEY0_PIN   3
#define CONFIG_BUTTON_KEY1_PIN   4
#define CONFIG_BUTTON_KEY2_PIN   5

// Button timing defaults, expressed in milliseconds.
// These are application-level interaction defaults, not hardware timings.
#define CONFIG_BUTTON_DEBOUNCE_MS  35
#define CONFIG_BUTTON_LONG_PRESS_MS 2000

// -----------------------------------------------------------------------------
// Filesystem configuration
// -----------------------------------------------------------------------------

// Enable or disable the LittleFS storage backend.
// The filesystem is mounted during SystemManager initialization.
// The partition must exist and contain a valid LittleFS filesystem.
#ifndef CONFIG_USE_LITTLEFS
#define CONFIG_USE_LITTLEFS 1
#endif

// -----------------------------------------------------------------------------
// SD card configuration
// -----------------------------------------------------------------------------

// Enable or disable the onboard SD card support.
// Set to 1 to initialize and use the SD card.
// Set to 0 to completely disable SD card support.
#ifndef CONFIG_SD_CARD_ENABLED
#define CONFIG_SD_CARD_ENABLED 1
#endif


// -----------------------------------------------------------------------------
// Real-time clock configuration
// -----------------------------------------------------------------------------

// Enable the onboard PCF8563 real-time clock and NTP synchronization.
#ifndef CONFIG_RTC_ENABLED
#define CONFIG_RTC_ENABLED 1
#endif

#ifndef CONFIG_RTC_SDA_PIN
#define CONFIG_RTC_SDA_PIN 19
#endif

#ifndef CONFIG_RTC_SCL_PIN
#define CONFIG_RTC_SCL_PIN 20
#endif

#ifndef CONFIG_RTC_I2C_ADDRESS
#define CONFIG_RTC_I2C_ADDRESS 0x51
#endif

// POSIX timezone definition.
// Germany: CET (UTC+1) / CEST (UTC+2), automatic DST.
#ifndef CONFIG_TIMEZONE
#define CONFIG_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#endif

// NTP servers. The RTC and ESP32 system clock store UTC; applications can
// apply a local timezone when formatting date/time for display.
#ifndef CONFIG_NTP_SERVER_1
#define CONFIG_NTP_SERVER_1 "pool.ntp.org"
#endif

#ifndef CONFIG_NTP_SERVER_2
#define CONFIG_NTP_SERVER_2 "time.google.com"
#endif

#ifndef CONFIG_NTP_SERVER_3
#define CONFIG_NTP_SERVER_3 "time.cloudflare.com"
#endif

// -----------------------------------------------------------------------------
// Power management configuration
// -----------------------------------------------------------------------------

#ifndef CONFIG_POWER_MANAGER_ENABLED
#define CONFIG_POWER_MANAGER_ENABLED 1
#endif

// Automatically enter Light Sleep after this period without user activity.
#ifndef CONFIG_LIGHT_SLEEP_ENABLED
#define CONFIG_LIGHT_SLEEP_ENABLED 1
#endif

// Idle timeout in milliseconds (60000 = 60 seconds).
#ifndef CONFIG_LIGHT_SLEEP_IDLE_TIMEOUT_MS
#define CONFIG_LIGHT_SLEEP_IDLE_TIMEOUT_MS 60000UL
#endif

// Select independently which hardware buttons wake the device from Light Sleep.
#ifndef CONFIG_LIGHT_SLEEP_WAKEUP_KEY0
#define CONFIG_LIGHT_SLEEP_WAKEUP_KEY0 1
#endif
#ifndef CONFIG_LIGHT_SLEEP_WAKEUP_KEY1
#define CONFIG_LIGHT_SLEEP_WAKEUP_KEY1 1
#endif
#ifndef CONFIG_LIGHT_SLEEP_WAKEUP_KEY2
#define CONFIG_LIGHT_SLEEP_WAKEUP_KEY2 1
#endif

// Deep Sleep can be entered manually by holding the selected button.
#ifndef CONFIG_DEEP_SLEEP_ENABLED
#define CONFIG_DEEP_SLEEP_ENABLED 1
#endif

// GPIO used to request Deep Sleep (default: KEY0 / GPIO3).
#ifndef CONFIG_DEEP_SLEEP_TRIGGER_PIN
#define CONFIG_DEEP_SLEEP_TRIGGER_PIN CONFIG_BUTTON_KEY0_PIN
#endif

// Required hold duration in milliseconds (2000 = 2 seconds).
#ifndef CONFIG_DEEP_SLEEP_TRIGGER_HOLD_MS
#define CONFIG_DEEP_SLEEP_TRIGGER_HOLD_MS 2000UL
#endif

// GPIO used to wake from Deep Sleep (default: KEY0 / GPIO3).
#ifndef CONFIG_DEEP_SLEEP_WAKEUP_PIN
#define CONFIG_DEEP_SLEEP_WAKEUP_PIN CONFIG_BUTTON_KEY0_PIN
#endif

// Also wake automatically after the configured duration.
#ifndef CONFIG_DEEP_SLEEP_TIMER_ENABLED
#define CONFIG_DEEP_SLEEP_TIMER_ENABLED 1
#endif

// Deep Sleep duration in seconds (1800 = 30 minutes).
#ifndef CONFIG_DEEP_SLEEP_DURATION_SEC
#define CONFIG_DEEP_SLEEP_DURATION_SEC 1800UL
#endif

// -----------------------------------------------------------------------------
// Battery monitoring configuration
// -----------------------------------------------------------------------------

// Enable or disable the onboard battery voltage monitor.
// Set to 0 to prevent BatteryManager initialization and ADC/GPIO access.
#ifndef CONFIG_BATTERY_MONITOR_ENABLED
#define CONFIG_BATTERY_MONITOR_ENABLED 0
#endif

// E1001 battery measurement circuit pins.
#ifndef CONFIG_BATTERY_ENABLE_PIN
#define CONFIG_BATTERY_ENABLE_PIN 21
#endif

#ifndef CONFIG_BATTERY_ADC_PIN
#define CONFIG_BATTERY_ADC_PIN 1
#endif

// Measurement timing and filtering.
#ifndef CONFIG_BATTERY_SAMPLE_COUNT
#define CONFIG_BATTERY_SAMPLE_COUNT 20
#endif

#ifndef CONFIG_BATTERY_SAMPLE_INTERVAL_MS
#define CONFIG_BATTERY_SAMPLE_INTERVAL_MS 5
#endif

#ifndef CONFIG_BATTERY_SETTLE_TIME_MS
#define CONFIG_BATTERY_SETTLE_TIME_MS 100
#endif

#ifndef CONFIG_BATTERY_UPDATE_INTERVAL_MS
#define CONFIG_BATTERY_UPDATE_INTERVAL_MS 300000
#endif

// The onboard voltage divider scales the battery voltage by 1:2.
#ifndef CONFIG_BATTERY_DIVIDER_MULTIPLIER
#define CONFIG_BATTERY_DIVIDER_MULTIPLIER 2.0f
#endif
