#include "WiFiManager.h"

#include <WiFi.h>
#include <Preferences.h>
#include <cstring>

#include "Logger.h"
#include "ProjectConfig.h"

namespace {

    constexpr char PREFERENCES_NAMESPACE[] = "wifi-config";

    Preferences preferences;

    WiFiManager::State currentState = WiFiManager::State::Disabled;

    bool preferencesReady = false;
    bool accessPointActive = false;

    uint32_t connectionStartedAt = 0;

    String savedSSID;
    String savedPassword;

    void loadCredentials() {

        savedSSID = preferences.getString("ssid", "");
        savedPassword = preferences.getString("pass", "");

    }

    bool startConnection() {

        if (savedSSID.isEmpty()) {
            LOG_WARNING("WIFI", "No saved Wi-Fi credentials available");
            return WiFiManager::startAccessPoint();
        }

        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);

        LOG_INFO("WIFI", "Connecting to network: %s", savedSSID.c_str());

        WiFi.begin(savedSSID.c_str(), savedPassword.c_str());

        connectionStartedAt = millis();
        currentState = WiFiManager::State::Connecting;
        accessPointActive = false;

        return true;
    }

}

namespace WiFiManager {

    bool begin() {

        if (!preferencesReady) {

            if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
                LOG_ERROR("WIFI", "Could not initialize Preferences");
                currentState = State::Error;
                return false;
            }

            preferencesReady = true;
        }

        loadCredentials();

        if (ProjectConfig::wifiStartMode == WIFI_START_DISABLED) {

            WiFi.mode(WIFI_OFF);
            currentState = State::Disabled;

            LOG_INFO("WIFI", "Wi-Fi startup disabled");
            return true;
        }

        if (ProjectConfig::wifiStartMode == WIFI_START_ON_DEMAND) {

            WiFi.mode(WIFI_OFF);
            currentState = State::Disabled;

            LOG_INFO("WIFI", "Wi-Fi waiting for on-demand activation");
            return true;
        }

        return enable();
    }

    void loop() {

    if (currentState == State::Connecting) {

        if (WiFi.status() == WL_CONNECTED) {

            currentState = State::Connected;

            LOG_INFO("WIFI", "Successfully connected to Wi-Fi");
            LOG_INFO("WIFI", "SSID: %s", WiFi.SSID().c_str());
            LOG_INFO("WIFI", "IP address: %s",
                     WiFi.localIP().toString().c_str());
            LOG_INFO("WIFI", "Signal strength: %d dBm",
                     WiFi.RSSI());

            return;
        }

        if (millis() - connectionStartedAt >=
            CONFIG_WIFI_CONNECT_TIMEOUT_MS) {

            LOG_ERROR("WIFI", "Wi-Fi connection failed!");
            LOG_WARNING("WIFI", "Connection timeout");
            LOG_WARNING("WIFI", "Starting configuration access point");

            WiFi.disconnect();
            startAccessPoint();

            return;
        }
    }

    if (currentState == State::Connected &&
        WiFi.status() != WL_CONNECTED) {

        LOG_ERROR("WIFI", "Wi-Fi connection lost!");
        currentState = State::Disconnected;
    }
}

    bool enable() {

        if (!preferencesReady) {
            LOG_ERROR("WIFI", "Wi-Fi manager has not been initialized");
            return false;
        }

        if (currentState == State::Connected ||
            currentState == State::Connecting) {
            return true;
        }

        loadCredentials();

        LOG_INFO("WIFI", "Enabling Wi-Fi");

        return startConnection();
    }

    void disable() {

        LOG_INFO("WIFI", "Disabling Wi-Fi");

        WiFi.softAPdisconnect(true);
        WiFi.disconnect(true, false);
        WiFi.mode(WIFI_OFF);

        accessPointActive = false;
        currentState = State::Disabled;
    }

    bool connect(const char* ssid, const char* password) {

        if (!preferencesReady || ssid == nullptr || password == nullptr) {
            return false;
        }

        String newSSID = ssid;
        newSSID.trim();

        if (newSSID.isEmpty()) {
            LOG_WARNING("WIFI", "SSID must not be empty");
            return false;
        }

        preferences.putString("ssid", newSSID);
        preferences.putString("pass", password);

        savedSSID = newSSID;
        savedPassword = password;

        return startConnection();
    }

    bool startAccessPoint() {

        const char* apPassword = CONFIG_WIFI_AP_PASSWORD;

        WiFi.mode(WIFI_AP);

        bool started = false;

        if (strlen(apPassword) == 0) {

            LOG_WARNING("WIFI", "Starting open configuration access point");

            started = WiFi.softAP(CONFIG_WIFI_AP_SSID);

        } else if (strlen(apPassword) >= 8) {

            LOG_INFO("WIFI", "Starting password-protected access point");

            started = WiFi.softAP(CONFIG_WIFI_AP_SSID, apPassword);

        } else {

            LOG_ERROR("WIFI", "Access point password must contain at least 8 characters");
            currentState = State::Error;
            return false;
        }

        if (!started) {
            LOG_ERROR("WIFI", "Could not start access point");
            currentState = State::Error;
            return false;
        }

        accessPointActive = true;
        currentState = State::AccessPoint;

        LOG_INFO("WIFI", "Access point started: %s",
                 CONFIG_WIFI_AP_SSID);

        LOG_INFO("WIFI", "Access point IP: %s",
                 WiFi.softAPIP().toString().c_str());

        return true;
    }

    void stopAccessPoint() {

        if (!accessPointActive) {
            return;
        }

        WiFi.softAPdisconnect(true);

        accessPointActive = false;

        LOG_INFO("WIFI", "Access point stopped");

        if (WiFi.status() == WL_CONNECTED) {
            currentState = State::Connected;
        } else {
            currentState = State::Disconnected;
        }
    }

    size_t scanNetworks(Network* networks, size_t maxNetworks) {

        if (networks == nullptr || maxNetworks == 0) {
            return 0;
        }

        const bool wasDisabled = currentState == State::Disabled;
        const bool wasAPActive = accessPointActive;

        LOG_INFO("WIFI", "Scanning for available networks");

        if (wasDisabled) {
            WiFi.mode(WIFI_STA);
        } else if (wasAPActive) {
            WiFi.mode(WIFI_AP_STA);
        }

        const int16_t found = WiFi.scanNetworks(false, true);

        size_t stored = 0;

        if (found >= 0) {

            for (int16_t i = 0; i < found && stored < maxNetworks; ++i) {

                String networkSSID = WiFi.SSID(i);

                // Hidden networks must be configured manually.
                if (networkSSID.isEmpty()) {
                    continue;
                }

                bool duplicate = false;

                for (size_t j = 0; j < stored; ++j) {
                    if (networks[j].ssid == networkSSID) {
                        duplicate = true;
                        break;
                    }
                }

                if (duplicate) {
                    continue;
                }

                networks[stored].ssid = networkSSID;
                networks[stored].rssi = WiFi.RSSI(i);
                networks[stored].secure =
                    WiFi.encryptionType(i) != WIFI_AUTH_OPEN;

                ++stored;
            }
        } else {
            LOG_WARNING("WIFI", "Network scan failed");
        }

        WiFi.scanDelete();

        // Restore the previous operating mode.
        if (wasDisabled) {
            WiFi.mode(WIFI_OFF);
        } else if (wasAPActive) {
            WiFi.mode(WIFI_AP);
        }

        LOG_INFO("WIFI", "Scan complete: %u network(s) stored",
                 static_cast<unsigned int>(stored));

        return stored;
    }

    bool isEnabled() {
        return currentState != State::Disabled;
    }

    bool isConnected() {
        return WiFi.status() == WL_CONNECTED;
    }

    bool isAccessPointActive() {
        return accessPointActive;
    }

    State getState() {
        return currentState;
    }

    String getSSID() {

        if (isConnected()) {
            return WiFi.SSID();
        }

        if (accessPointActive) {
            return String(CONFIG_WIFI_AP_SSID);
        }

        return "";
    }

    String getIPAddress() {

        if (isConnected()) {
            return WiFi.localIP().toString();
        }

        if (accessPointActive) {
            return WiFi.softAPIP().toString();
        }

        return "";
    }

}
