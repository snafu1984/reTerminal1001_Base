#pragma once

namespace OTAManager {

    /**
     * @brief Starts the OTA service when a Wi-Fi station connection is available.
     */
    bool begin();

    /**
     * @brief Keeps the OTA service synchronized with the Wi-Fi connection state.
     *
     * The service is started after a station connection becomes available and
     * stopped when that connection is lost or Wi-Fi is disabled.
     */
    void loop(bool wifiConnected);

    /**
     * @brief Stops the OTA service.
     */
    void stop();

    /**
     * @brief Returns whether the OTA service is currently active.
     */
    bool isRunning();

} // namespace OTAManager
