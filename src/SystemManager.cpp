#include "SystemManager.h"

#include "Logger.h"
#include "ProjectConfig.h"
#include "StorageManager.h"
#include "WiFiManager.h"
#include "WebServerManager.h"
#include "DisplayManager.h"
#include "ButtonManager.h"

namespace {

    bool initialized = false;

    // Cached values prevent unnecessary full ePaper refreshes.
    bool displayStatusCached = false;
    bool lastAccessPointActive = false;
    String lastNetworkStatus;
    String lastNetworkName;
    String lastIPAddress;

   /**
    * @brief Converts the WiFiManager state into an English display label.
    */
    const char* getNetworkStatusText() {

        switch (WiFiManager::getState()) {

            case WiFiManager::State::Disabled:
                return "Disabled";

            case WiFiManager::State::Disconnected:
                return "Disconnected";

            case WiFiManager::State::Connecting:
                return "Connecting...";

            case WiFiManager::State::Connected:
                return "Connected";

            case WiFiManager::State::AccessPoint:
                return "Access Point active";

            case WiFiManager::State::Error:
            default:
                return "Error";
        }
    }

    /**
     * @brief Updates the startup screen when the network state has changed.
     */
    void updateDisplayStatus() {

        if (!DisplayManager::isInitialized()) {
            return;
        }

        DisplayManager::Status status;
        status.firmwareVersion = ProjectConfig::version;
        status.networkStatus = getNetworkStatusText();
        status.accessPointActive = WiFiManager::isAccessPointActive();
        status.networkName = WiFiManager::getSSID();
        status.ipAddress = WiFiManager::getIPAddress();

        const bool changed =
            !displayStatusCached ||
            lastNetworkStatus != status.networkStatus ||
            lastNetworkName != status.networkName ||
            lastIPAddress != status.ipAddress ||
            lastAccessPointActive != status.accessPointActive;

        if (!changed) {
            return;
        }

        if (DisplayManager::showHelloWorld(status)) {
            lastNetworkStatus = status.networkStatus;
            lastNetworkName = status.networkName;
            lastIPAddress = status.ipAddress;
            lastAccessPointActive = status.accessPointActive;
            displayStatusCached = true;
        }
    }

} // anonymous namespace

namespace SystemManager {

    void begin() {

        if (initialized) {
            return;
        }

        Logger::begin();

        LOG_INFO("SYSTEM", "Starting %s v%s",
                 ProjectConfig::name,
                 ProjectConfig::version);

        LOG_INFO("SYSTEM", "Display configuration: %ux%u, %s",
                 ProjectConfig::displayWidth,
                 ProjectConfig::displayHeight,
                 ProjectConfig::displayLandscape ? "Landscape" : "Portrait");

        LOG_INFO("SYSTEM", "WiFi start mode: %u",
                 ProjectConfig::wifiStartMode);

        LOG_INFO("SYSTEM", "LittleFS enabled: %s",
                 ProjectConfig::littleFsEnabled ? "YES" : "NO");

        // Initialize hardware buttons before entering the main update loop.
        if (!ButtonManager::begin()) {
            LOG_WARNING("SYSTEM", "Button manager initialization failed");
        }

        // Initialize storage if enabled.
        if (ProjectConfig::littleFsEnabled) {

            if (!StorageManager::begin()) {
                LOG_WARNING("SYSTEM", "Storage initialization failed");
            }

        } else {

            LOG_INFO("SYSTEM", "Storage disabled by configuration");

        }

        LOG_INFO("SYSTEM", "StorageManager initialization finished");

        // Initialize Wi-Fi before drawing the initial network status.
        if (!WiFiManager::begin()) {
            LOG_WARNING("SYSTEM", "WiFi initialization failed");
        }

        // Initialize the web server.
        if (!WebServerManager::begin()) {
            LOG_WARNING("SYSTEM", "Web server initialization failed");
        }

        // Initialize the display after the other core services.
        if (!DisplayManager::begin()) {
            LOG_WARNING("SYSTEM", "Display initialization failed");
        }

        // Draw the initial screen. The network status will be refreshed later
        // if the station connection succeeds or the setup AP becomes active.
        updateDisplayStatus();

        initialized = true;

        LOG_INFO("SYSTEM", "System initialization complete");
    }

    void loop() {

        if (!initialized) {
            return;
        }

        WiFiManager::loop();

        // A long press of KEY1 + KEY2 toggles the Wi-Fi subsystem.
        ButtonManager::loop();

        if (ButtonManager::consumeWifiToggleRequest()) {

            if (WiFiManager::isEnabled()) {
                LOG_INFO("SYSTEM", "Wi-Fi toggle requested: disabling Wi-Fi");
                WiFiManager::disable();
            } else {
                LOG_INFO("SYSTEM", "Wi-Fi toggle requested: enabling Wi-Fi");
                if (!WiFiManager::enable()) {
                    LOG_ERROR("SYSTEM", "Could not enable Wi-Fi");
                }
            }
        }

        WebServerManager::loop();

        // Update the ePaper only when the network state or address changes.
        updateDisplayStatus();
    }

    bool isInitialized() {
        return initialized;
    }

} // namespace SystemManager
