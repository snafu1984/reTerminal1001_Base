
#pragma once

#include <Arduino.h>
#include <SPI.h>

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
        bool batteryAvailable = false;
        uint8_t batteryPercent = 0;
    };

    /**
     * @brief Initializes the reTerminal E1001 display.
     */
    bool begin();

    /**
     * @brief Clears the display to white and performs a full refresh.
     */
    bool clear();

    /**
     * @brief Draws the startup screen and refreshes the display.
     */
    bool showHelloWorld(const Status& status);

    /**
     * @brief Returns whether the display has been initialized.
     */
    bool isInitialized();

    /**
     * @brief Returns the SPI instance used by the display.
     */
    SPIClass* getSPIInstance();

} // namespace DisplayManager
