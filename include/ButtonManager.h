#pragma once

namespace ButtonManager {

    /**
     * @brief Initializes the hardware buttons.
     * @return true if the button inputs were initialized.
     */
    bool begin();

    /**
     * @brief Updates button states and detects configured gestures.
     * Call this regularly from the main application loop.
     */
    void loop();

    /**
     * @brief Returns and clears a pending Wi-Fi toggle request.
     * @return true once for each recognized long-press gesture.
     */
    bool consumeWifiToggleRequest();

    /**
     * @brief Returns and clears whether any monitored button changed state.
     */
    bool consumeActivity();

} // namespace ButtonManager
