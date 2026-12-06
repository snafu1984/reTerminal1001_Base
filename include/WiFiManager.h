#pragma once

#include <Arduino.h>

namespace WiFiManager {

    enum class State : uint8_t {
        Disabled,
        Disconnected,
        Connecting,
        Connected,
        AccessPoint,
        Error
    };

    struct Network {
        String ssid;
        int32_t rssi;
        bool secure;
    };

    /**
     * @brief Initializes the Wi-Fi manager.
     */
    bool begin();

    /**
     * @brief Handles periodic Wi-Fi state updates.
     */
    void loop();

    /**
     * @brief Enables Wi-Fi and connects using stored credentials.
     */
    bool enable();

    /**
     * @brief Disables Wi-Fi completely.
     */
    void disable();

    /**
     * @brief Saves credentials and starts a connection attempt.
     */
    bool connect(const char* ssid, const char* password);

    /**
     * @brief Starts the configuration access point.
     */
    bool startAccessPoint();

    /**
     * @brief Stops the configuration access point.
     */
    void stopAccessPoint();

    /**
     * @brief Scans for available Wi-Fi networks.
     * @return Number of networks written to the supplied array.
     */
    size_t scanNetworks(Network* networks, size_t maxNetworks);

    bool isEnabled();
    bool isConnected();
    bool isAccessPointActive();

    State getState();

    String getSSID();
    String getIPAddress();

}
