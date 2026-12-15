#include "ButtonManager.h"

#include <Arduino.h>

#include "Logger.h"
#include "ProjectConfig.h"

namespace {

    // The E1001 buttons are active-low and have external pull-up resistors.
    constexpr uint8_t PRESSED_LEVEL = LOW;

    struct ButtonState {
        uint8_t pin;
        bool rawPressed = false;
        bool stablePressed = false;
        uint32_t lastRawChange = 0;
    };

    ButtonState key1;
    ButtonState key2;

    bool initialized = false;
    bool comboArmed = true;
    bool comboTracking = false;
    bool wifiToggleRequested = false;
    bool activityDetected = false;
    uint32_t comboStartedAt = 0;

    /**
     * @brief Updates one button using a time-based debounce filter.
     */
    void updateButton(ButtonState& button, uint32_t now) {

        const bool pressed = digitalRead(button.pin) == PRESSED_LEVEL;

        if (pressed != button.rawPressed) {
            activityDetected = true;
            button.rawPressed = pressed;
            button.lastRawChange = now;
        }

        if (button.stablePressed != button.rawPressed &&
            now - button.lastRawChange >= ProjectConfig::buttonDebounceMs) {

            button.stablePressed = button.rawPressed;
        }
    }

} // anonymous namespace

namespace ButtonManager {

    bool begin() {

        // Assign the configured pins before setting their input modes.
        key1.pin = ProjectConfig::key1Pin;
        key2.pin = ProjectConfig::key2Pin;

        // The E1001 already provides hardware pull-up resistors for these keys.
        pinMode(key1.pin, INPUT);
        pinMode(key2.pin, INPUT);

        const uint32_t now = millis();

        key1.rawPressed = digitalRead(key1.pin) == PRESSED_LEVEL;
        key1.stablePressed = key1.rawPressed;
        key1.lastRawChange = now;

        key2.rawPressed = digitalRead(key2.pin) == PRESSED_LEVEL;
        key2.stablePressed = key2.rawPressed;
        key2.lastRawChange = now;

        // Do not interpret buttons held during boot as a user gesture.
        comboArmed = !(key1.stablePressed && key2.stablePressed);
        comboTracking = false;
        wifiToggleRequested = false;
        activityDetected = false;
        initialized = true;

        LOG_INFO("BUTTON", "Button manager initialized (KEY1: GPIO%u, KEY2: GPIO%u)",
                 static_cast<unsigned int>(key1.pin),
                 static_cast<unsigned int>(key2.pin));

        return true;
    }

    void loop() {

        if (!initialized) {
            return;
        }

        const uint32_t now = millis();

        updateButton(key1, now);
        updateButton(key2, now);

        const bool bothPressed = key1.stablePressed && key2.stablePressed;

        if (!bothPressed) {

            // Rearm only after both keys have been released.
            if (!key1.stablePressed && !key2.stablePressed) {
                comboArmed = true;
            }

            comboTracking = false;
            return;
        }

        if (!comboArmed) {
            return;
        }

        if (!comboTracking) {
            comboTracking = true;
            comboStartedAt = now;
            return;
        }

        if (now - comboStartedAt >= ProjectConfig::buttonLongPressMs) {

            wifiToggleRequested = true;
            comboArmed = false;
            comboTracking = false;

            LOG_INFO("BUTTON", "KEY1 + KEY2 long press detected");
        }
    }

    bool consumeWifiToggleRequest() {

        if (!wifiToggleRequested) {
            return false;
        }

        wifiToggleRequested = false;
        return true;
    }

    bool consumeActivity() {
        const bool detected = activityDetected;
        activityDetected = false;
        return detected;
    }

} // namespace ButtonManager
