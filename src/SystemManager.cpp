
#include "SystemManager.h"

#include "config.h"
#include "Logger.h"
#include "ProjectConfig.h"
#include "StorageManager.h"
#include "WiFiManager.h"
#if CONFIG_OTA_ENABLED
#include "OTAManager.h"
#endif
#include "WebServerManager.h"
#include "DisplayManager.h"
#include "ButtonManager.h"
#include "PowerManager.h"

#if CONFIG_SD_CARD_ENABLED
#include "SDCardManager.h"
#endif

#if CONFIG_BATTERY_MONITOR_ENABLED
#include "BatteryManager.h"
#endif

#if CONFIG_RTC_ENABLED
#include "RTCManager.h"
#endif

namespace {

    bool initialized = false;

    // Cached values prevent unnecessary full ePaper refreshes.
    bool displayStatusCached = false;
    bool lastAccessPointActive = false;
    bool lastBatteryAvailable = false;
    uint8_t lastBatteryPercent = 0;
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

#if CONFIG_BATTERY_MONITOR_ENABLED
        status.batteryAvailable = BatteryManager::isAvailable();
        if (status.batteryAvailable) {
            status.batteryPercent = BatteryManager::getStateOfCharge();
        }
#endif

        const bool changed =
            !displayStatusCached ||
            lastNetworkStatus != status.networkStatus ||
            lastNetworkName != status.networkName ||
            lastIPAddress != status.ipAddress ||
            lastAccessPointActive != status.accessPointActive ||
            lastBatteryAvailable != status.batteryAvailable ||
            (status.batteryAvailable &&
             lastBatteryPercent != status.batteryPercent);

        if (!changed) {
            return;
        }

        if (DisplayManager::showHelloWorld(status)) {
            lastNetworkStatus = status.networkStatus;
            lastNetworkName = status.networkName;
            lastIPAddress = status.ipAddress;
            lastAccessPointActive = status.accessPointActive;
            lastBatteryAvailable = status.batteryAvailable;
            lastBatteryPercent = status.batteryPercent;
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

        LOG_INFO(
            "SYSTEM",
            "Starting %s v%s",
            ProjectConfig::name,
            ProjectConfig::version
        );

        LOG_INFO(
            "SYSTEM",
            "Display configuration: %ux%u, %s",
            ProjectConfig::displayWidth,
            ProjectConfig::displayHeight,
            ProjectConfig::displayLandscape ? "Landscape" : "Portrait"
        );

        LOG_INFO(
            "SYSTEM",
            "WiFi start mode: %u",
            ProjectConfig::wifiStartMode
        );

        LOG_INFO(
            "SYSTEM",
            "LittleFS enabled: %s",
            ProjectConfig::littleFsEnabled ? "YES" : "NO"
        );

        LOG_INFO(
            "SYSTEM",
            "SD card support: %s",
            CONFIG_SD_CARD_ENABLED ? "ENABLED" : "DISABLED"
        );

        LOG_INFO(
            "SYSTEM",
            "Battery monitor: %s",
            CONFIG_BATTERY_MONITOR_ENABLED ? "ENABLED" : "DISABLED"
        );

        LOG_INFO(
            "SYSTEM",
            "RTC support: %s",
            CONFIG_RTC_ENABLED ? "ENABLED" : "DISABLED"
        );

        LOG_INFO(
            "SYSTEM",
            "OTA support: %s",
            CONFIG_OTA_ENABLED ? "ENABLED" : "DISABLED"
        );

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

#if CONFIG_RTC_ENABLED
        // Restore system time from the battery-backed RTC before Wi-Fi starts.
        if (!RTCManager::begin()) {
            LOG_WARNING("SYSTEM", "RTC initialization failed; NTP will be used when Wi-Fi connects");
        }
#else
        LOG_INFO("SYSTEM", "RTC support disabled by configuration");
#endif

        // Initialize Wi-Fi before drawing the initial network status.
        if (!WiFiManager::begin()) {
            LOG_WARNING("SYSTEM", "WiFi initialization failed");
        }

        // Initialize the web server.
        if (!WebServerManager::begin()) {
            LOG_WARNING("SYSTEM", "Web server initialization failed");
        }

        // Initialize the display.
        if (!DisplayManager::begin()) {
            LOG_WARNING("SYSTEM", "Display initialization failed");
        }

        // Draw the initial screen before starting SD card initialization.
        updateDisplayStatus();

#if CONFIG_SD_CARD_ENABLED

        // Initialize the SD card manager using the display SPI instance.
        if (DisplayManager::isInitialized()) {

            SPIClass* displaySPI = DisplayManager::getSPIInstance();

            if (displaySPI != nullptr) {

                if (!SDCardManager::begin(*displaySPI)) {
                    LOG_WARNING(
                        "SYSTEM",
                        "SD card manager initialization failed"
                    );
                }

            } else {

                LOG_ERROR(
                    "SYSTEM",
                    "Could not obtain display SPI instance"
                );

            }

        } else {

            LOG_WARNING(
                "SYSTEM",
                "SD initialization skipped: display unavailable"
            );

        }

#else

        LOG_INFO("SYSTEM", "SD card support disabled by configuration");

#endif

#if CONFIG_BATTERY_MONITOR_ENABLED
        // Initialize the onboard battery monitor when enabled in config.h.
        if (!BatteryManager::begin()) {
            LOG_WARNING("SYSTEM", "Battery monitor initialization failed");
        }
#else
        LOG_INFO("SYSTEM", "Battery monitor disabled by configuration");
#endif

        if (ProjectConfig::powerManagerEnabled) {
            if (!PowerManager::begin()) {
                LOG_WARNING("SYSTEM", "Power manager initialization failed");
            }
        }

        initialized = true;

        LOG_INFO("SYSTEM", "System initialization complete");
    }

    void loop() {

        if (!initialized) {
            return;
        }

#if CONFIG_SD_CARD_ENABLED
        SDCardManager::loop();
#endif

#if CONFIG_BATTERY_MONITOR_ENABLED
        BatteryManager::loop();
#endif

        WiFiManager::loop();

#if CONFIG_OTA_ENABLED
        // Keep OTA available while a Wi-Fi station connection is active.
        OTAManager::loop(WiFiManager::isConnected());
#endif

#if CONFIG_RTC_ENABLED
        // Start NTP after a station connection is available and write each
        // successful NTP update back to the hardware RTC.
        RTCManager::loop(WiFiManager::isConnected());
#endif

        // A long press of KEY1 + KEY2 toggles the Wi-Fi subsystem.
        ButtonManager::loop();

        if (ButtonManager::consumeWifiToggleRequest()) {

            if (WiFiManager::isEnabled()) {

                LOG_INFO(
                    "SYSTEM",
                    "Wi-Fi toggle requested: disabling Wi-Fi"
                );

                WiFiManager::disable();

            } else {

                LOG_INFO(
                    "SYSTEM",
                    "Wi-Fi toggle requested: enabling Wi-Fi"
                );

                if (!WiFiManager::enable()) {
                    LOG_ERROR("SYSTEM", "Could not enable Wi-Fi");
                }
            }
        }

        WebServerManager::loop();

        // Update the ePaper only when displayed network or battery data changes.
        // Battery readings are frequent, but the display refreshes only when the
        // integer percentage changes (or the first valid reading becomes available).
        updateDisplayStatus();

        // Power management runs last so all regular module updates have
        // completed before a sleep transition is considered.
        PowerManager::loop();
    }

    bool isInitialized() {
        return initialized;
    }

} // namespace SystemManager
