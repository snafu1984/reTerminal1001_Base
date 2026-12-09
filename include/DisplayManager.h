#pragma once

#include <Arduino.h>

namespace DisplayManager {

    /**
     * @brief Network and firmware information shown on the startup screen.
     *
     * The SystemManager creates this structure. DisplayManager does not access
     * WiFiManager or other application modules directly.
     */
    struct Status {
        const char* firmwareVersion = "";
        const char* networkStatus = "Unknown";
        bool accessPointActive = false;
        String networkName;
        String ipAddress;
    };

    /**
     * @brief Initializes the reTerminal E1001 display.
     * @return true if the display was initialized successfully.
     */
    bool begin();

    /**
     * @brief Clears the display to white and performs a full refresh.
     * @return true if the refresh completed successfully.
     */
    bool clear();

    /**
     * @brief Draws the Hello World startup screen and refreshes the display.
     * @param status Firmware and network information supplied by SystemManager.
     * @return true if the refresh completed successfully.
     */
    bool showHelloWorld(const Status& status);

    /**
     * @brief Returns whether the display has been initialized.
     */
    bool isInitialized();

} // namespace DisplayManager
