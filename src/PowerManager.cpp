/*
 * PowerManager.cpp - ESP32-S3 power management for the reTerminal E1001
 *
 * Light Sleep is entered automatically after inactivity while Wi-Fi is off.
 * Deep Sleep is requested by holding a configurable button and can also wake
 * on a timer.
 */

#include "PowerManager.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <esp_err.h>

#include "ButtonManager.h"
#include "Logger.h"
#include "ProjectConfig.h"
#include "WiFiManager.h"
#include "WebServerManager.h"
#if CONFIG_OTA_ENABLED
#include "OTAManager.h"
#endif
#if CONFIG_BATTERY_MONITOR_ENABLED
#include "BatteryManager.h"
#endif
#if CONFIG_SD_CARD_ENABLED
#include "SDCardManager.h"
#endif

namespace {

    constexpr uint8_t PRESSED_LEVEL = LOW;

    bool initialized = false;
    bool lightSleeping = false;
    // Debounce state for the configurable Deep Sleep trigger GPIO.
    bool triggerRawPressed = false;
    bool triggerStablePressed = false;
    bool triggerArmed = false;
    bool deepSleepRequestPending = false;
    uint32_t triggerLastRawChange = 0;
    uint32_t triggerPressStartedAt = 0;
    uint32_t lastActivityAt = 0;
    PowerManager::WakeupReason lastWakeupReason =
        PowerManager::WakeupReason::Unknown;

    const char* buttonNameForPin(uint8_t pin) {
        if (pin == ProjectConfig::key0Pin) return "KEY0";
        if (pin == ProjectConfig::key1Pin) return "KEY1";
        if (pin == ProjectConfig::key2Pin) return "KEY2";
        return nullptr;
    }

    void logButtonPin(const char* prefix, uint8_t pin) {
        const char* buttonName = buttonNameForPin(pin);
        if (buttonName != nullptr) {
            LOG_INFO("POWER", "%s: %s (GPIO%d)", prefix, buttonName, pin);
        } else {
            LOG_INFO("POWER", "%s: GPIO%d (not assigned to KEY0/KEY1/KEY2)",
                     prefix, pin);
        }
    }

    // Avoid entering Light Sleep while any physical key is held, even if that
    // key is not configured as a wake source. This prevents a held key from
    // being missed when the sleep transition starts.
    bool anyWakeButtonPressed() {
        return digitalRead(ProjectConfig::key0Pin) == PRESSED_LEVEL ||
               digitalRead(ProjectConfig::key1Pin) == PRESSED_LEVEL ||
               digitalRead(ProjectConfig::key2Pin) == PRESSED_LEVEL;
    }

    void updateDeepSleepTrigger(uint32_t now) {
        const bool pressed =
            digitalRead(ProjectConfig::deepSleepTriggerPin) == PRESSED_LEVEL;

        if (pressed != triggerRawPressed) {
            triggerRawPressed = pressed;
            triggerLastRawChange = now;
            lastActivityAt = now;
        }

        if (triggerStablePressed != triggerRawPressed &&
            now - triggerLastRawChange >= ProjectConfig::buttonDebounceMs) {

            triggerStablePressed = triggerRawPressed;

            if (triggerStablePressed) {
                triggerPressStartedAt = now;
            } else {
                // A long press is executed on release so KEY0 is not held low
                // when the active-low Deep Sleep wake source is armed.
                if (deepSleepRequestPending) {
                    deepSleepRequestPending = false;
                    PowerManager::enterDeepSleep();
                }
                triggerArmed = true;
            }
        }

        if (ProjectConfig::deepSleepEnabled && triggerStablePressed && triggerArmed &&
            !deepSleepRequestPending &&
            now - triggerPressStartedAt >= ProjectConfig::deepSleepTriggerHoldMs) {

            deepSleepRequestPending = true;
            triggerArmed = false;
            const char* buttonName =
                buttonNameForPin(ProjectConfig::deepSleepTriggerPin);
            if (buttonName != nullptr) {
                LOG_INFO("POWER", "Deep Sleep trigger %s (GPIO%d) held; release to enter Deep Sleep",
                         buttonName, ProjectConfig::deepSleepTriggerPin);
            } else {
                LOG_INFO("POWER", "Deep Sleep trigger GPIO%d held; release to enter Deep Sleep",
                         ProjectConfig::deepSleepTriggerPin);
            }
        }
    }

    bool sleepIsSafe() {
        // Keep network services awake. This also protects active HTTP and OTA
        // sessions because those services require an enabled Wi-Fi interface.
        if (WiFiManager::isEnabled() || WiFiManager::isConnected() ||
            WiFiManager::isAccessPointActive()) {
            return false;
        }

#if CONFIG_OTA_ENABLED
        if (OTAManager::isRunning()) {
            return false;
        }
#endif

        if (anyWakeButtonPressed()) {
            return false;
        }

        return true;
    }

    // Configure only the keys selected in config.h as Light Sleep wake sources.
    bool configureLightSleepWakeup() {
        struct WakePin {
            uint8_t pin;
            bool enabled;
        };

        const WakePin pins[] = {
            { ProjectConfig::key0Pin, ProjectConfig::lightSleepWakeKey0 },
            { ProjectConfig::key1Pin, ProjectConfig::lightSleepWakeKey1 },
            { ProjectConfig::key2Pin, ProjectConfig::lightSleepWakeKey2 }
        };

        bool atLeastOnePinEnabled = false;
        for (const WakePin& wakePin : pins) {
            if (!wakePin.enabled) {
                continue;
            }

            atLeastOnePinEnabled = true;
            const gpio_num_t pin = static_cast<gpio_num_t>(wakePin.pin);
            const esp_err_t result = gpio_wakeup_enable(pin, GPIO_INTR_LOW_LEVEL);
            if (result != ESP_OK) {
                LOG_ERROR("POWER", "Could not configure GPIO wake-up on GPIO%d: %s",
                          static_cast<int>(pin), esp_err_to_name(result));
                return false;
            }
        }

        if (!atLeastOnePinEnabled) {
            LOG_ERROR("POWER", "Light Sleep requires at least one enabled wake-up button");
            return false;
        }

        const esp_err_t result = esp_sleep_enable_gpio_wakeup();
        if (result != ESP_OK) {
            LOG_ERROR("POWER", "Could not enable GPIO wake-up: %s",
                      esp_err_to_name(result));
            return false;
        }

        return true;
    }

    void disableLightSleepWakeup() {
        gpio_wakeup_disable(static_cast<gpio_num_t>(ProjectConfig::key0Pin));
        gpio_wakeup_disable(static_cast<gpio_num_t>(ProjectConfig::key1Pin));
        gpio_wakeup_disable(static_cast<gpio_num_t>(ProjectConfig::key2Pin));
        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
    }

} // anonymous namespace

namespace PowerManager {

    bool begin() {
        if (initialized) {
            return true;
        }

        if (!ProjectConfig::powerManagerEnabled) {
            LOG_INFO("POWER", "Power management disabled by configuration");
            initialized = true;
            return true;
        }

        pinMode(ProjectConfig::deepSleepTriggerPin, INPUT);
        pinMode(ProjectConfig::deepSleepWakeupPin, INPUT);

        const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
        switch (cause) {
            case ESP_SLEEP_WAKEUP_TIMER:
                lastWakeupReason = WakeupReason::Timer;
                LOG_INFO("POWER", "Wake-up reason: Deep Sleep timer");
                break;

            case ESP_SLEEP_WAKEUP_EXT0:
                lastWakeupReason = WakeupReason::DeepSleepButton;
                logButtonPin("Wake-up reason", ProjectConfig::deepSleepWakeupPin);
                break;

            case ESP_SLEEP_WAKEUP_UNDEFINED:
                lastWakeupReason = WakeupReason::Unknown;
                LOG_INFO("POWER", "Cold boot (not resumed from Deep Sleep)");
                break;

            default:
                lastWakeupReason = WakeupReason::Other;
                LOG_INFO("POWER", "Wake-up reason: %d", static_cast<int>(cause));
                break;
        }

        const uint32_t now = millis();
        triggerRawPressed = digitalRead(ProjectConfig::deepSleepTriggerPin) == PRESSED_LEVEL;
        triggerStablePressed = triggerRawPressed;
        triggerLastRawChange = now;
        triggerArmed = !triggerStablePressed;
        triggerPressStartedAt = now;
        deepSleepRequestPending = false;
        lastActivityAt = now;
        initialized = true;

        LOG_INFO(
            "POWER",
            "Power manager initialized (Light Sleep idle: %lu ms, Deep Sleep trigger: GPIO%d for %lu ms, wake: GPIO%d, timer: %lu s)",
            static_cast<unsigned long>(ProjectConfig::lightSleepIdleTimeoutMs),
            ProjectConfig::deepSleepTriggerPin,
            static_cast<unsigned long>(ProjectConfig::deepSleepTriggerHoldMs),
            ProjectConfig::deepSleepWakeupPin,
            static_cast<unsigned long>(ProjectConfig::deepSleepDurationSec)
        );

        return true;
    }

    void loop() {
        if (!initialized || !ProjectConfig::powerManagerEnabled) {
            return;
        }

        const uint32_t now = millis();

        if (ButtonManager::consumeActivity()) {
            lastActivityAt = now;
        }

        updateDeepSleepTrigger(now);

        if (deepSleepRequestPending) {
            return;
        }

        if (!ProjectConfig::lightSleepEnabled || !sleepIsSafe()) {
            // Do not accumulate idle time while a network service is active.
            lastActivityAt = now;
            return;
        }

        if (now - lastActivityAt >= ProjectConfig::lightSleepIdleTimeoutMs) {
            enterLightSleep();
        }
    }

    bool enterLightSleep() {
        if (!ProjectConfig::powerManagerEnabled ||
            !ProjectConfig::lightSleepEnabled || !sleepIsSafe()) {
            return false;
        }

        LOG_INFO("POWER", "Entering Light Sleep");

        // The project logger writes to Serial1, not Serial.
        // Wait until the log message has been transmitted before sleeping.
        Serial1.flush();

        if (!configureLightSleepWakeup()) {
            disableLightSleepWakeup();
            lastActivityAt = millis();
            return false;
        }

        lightSleeping = true;
        const esp_err_t result = esp_light_sleep_start();

        disableLightSleepWakeup();
        lightSleeping = false;

        if (result != ESP_OK) {
            LOG_ERROR("POWER", "Light Sleep failed: %s", esp_err_to_name(result));
            lastActivityAt = millis();
            return false;
        }

        // Reinitialize the button debouncers after the sleep transition.
        ButtonManager::begin();
        const uint32_t now = millis();
        triggerRawPressed = digitalRead(ProjectConfig::deepSleepTriggerPin) == PRESSED_LEVEL;
        triggerStablePressed = triggerRawPressed;
        triggerLastRawChange = now;
        triggerArmed = !triggerStablePressed;
        triggerPressStartedAt = now;
        deepSleepRequestPending = false;
        lastActivityAt = now;

        LOG_INFO("POWER", "Woke from Light Sleep");
        return true;
    }

    bool enterDeepSleep() {
        if (!ProjectConfig::powerManagerEnabled || !ProjectConfig::deepSleepEnabled) {
            return false;
        }

        LOG_INFO("POWER", "Preparing system for Deep Sleep");

        // Stop services that must not remain active while the ESP32 sleeps.
#if CONFIG_OTA_ENABLED
        OTAManager::stop();
#endif
        WebServerManager::stop();
        WiFiManager::disable();

#if CONFIG_BATTERY_MONITOR_ENABLED
        BatteryManager::prepareForSleep();
#endif

#if CONFIG_SD_CARD_ENABLED
        SDCardManager::prepareForSleep();
#endif

        // Wait until both the trigger and wake-up buttons are released.
        while (digitalRead(ProjectConfig::deepSleepTriggerPin) == PRESSED_LEVEL ||
               digitalRead(ProjectConfig::deepSleepWakeupPin) == PRESSED_LEVEL) {
            delay(20);
        }
        delay(ProjectConfig::buttonDebounceMs);

        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);

        // The configured wake GPIO must be RTC-capable for EXT0 wake-up.
        // The default E1001 setting is KEY0 / GPIO3, which meets this requirement.
        const gpio_num_t wakePin =
            static_cast<gpio_num_t>(ProjectConfig::deepSleepWakeupPin);
        rtc_gpio_pullup_en(wakePin);
        rtc_gpio_pulldown_dis(wakePin);

        const esp_err_t extResult = esp_sleep_enable_ext0_wakeup(wakePin, 0);
        if (extResult != ESP_OK) {
            LOG_ERROR("POWER", "Could not configure Deep Sleep wake-up on GPIO%d: %s",
                      static_cast<int>(wakePin), esp_err_to_name(extResult));
            return false;
        }

        if (ProjectConfig::deepSleepTimerEnabled) {
            const uint64_t durationUs =
                static_cast<uint64_t>(ProjectConfig::deepSleepDurationSec) * 1000000ULL;
            const esp_err_t timerResult = esp_sleep_enable_timer_wakeup(durationUs);
            if (timerResult != ESP_OK) {
                LOG_ERROR("POWER", "Could not configure Deep Sleep timer: %s",
                          esp_err_to_name(timerResult));
                return false;
            }
        }

        LOG_INFO(
            "POWER",
            "Entering Deep Sleep (GPIO%d wake-up%s)",
            ProjectConfig::deepSleepWakeupPin,
            ProjectConfig::deepSleepTimerEnabled ? " + timer" : ""
        );

        Serial1.flush();
        esp_deep_sleep_start();

        // esp_deep_sleep_start() does not return.
        return true;
    }

    void resetIdleTimer() {
        lastActivityAt = millis();
    }

    WakeupReason getWakeupReason() {
        return lastWakeupReason;
    }

    bool isDeepSleepWakeup() {
        return lastWakeupReason == WakeupReason::Timer ||
               lastWakeupReason == WakeupReason::DeepSleepButton;
    }

    bool isLightSleeping() {
        return lightSleeping;
    }

} // namespace PowerManager
