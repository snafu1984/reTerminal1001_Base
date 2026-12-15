#pragma once

#include <Arduino.h>

namespace PowerManager {

    enum class WakeupReason : uint8_t {
        Unknown,
        Timer,
        DeepSleepButton,
        Other
    };

    /** Initialize power management and report the previous wake-up reason. */
    bool begin();

    /** Monitor activity and enter Light Sleep when the idle timeout expires. */
    void loop();

    /** Enter Deep Sleep; wake on the configured GPIO or timer. */
    bool enterDeepSleep();

    /** Enter Light Sleep; wake on the enabled button GPIOs. */
    bool enterLightSleep();

    /** Reset the inactivity timer after user activity. */
    void resetIdleTimer();

    /** Return the wake-up reason from the most recent Deep Sleep boot. */
    WakeupReason getWakeupReason();

    /** Return true when the previous boot was caused by Deep Sleep wake-up. */
    bool isDeepSleepWakeup();

    /** Return true while the Light Sleep routine is executing. */
    bool isLightSleeping();

} // namespace PowerManager
