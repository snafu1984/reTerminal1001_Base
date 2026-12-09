
#include "SystemManager.h"

#include "Logger.h"
#include "ProjectConfig.h"
#include "StorageManager.h"
#include "WiFiManager.h"
#include "WebServerManager.h"

namespace {

    bool initialized = false;

}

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

        // Initialize storage if enabled.
        if (ProjectConfig::littleFsEnabled) {

            if (!StorageManager::begin()) {
                LOG_WARNING("SYSTEM", "Storage initialization failed");
            }

        } else {

            LOG_INFO("SYSTEM", "Storage disabled by configuration");

        }

        LOG_INFO("SYSTEM", "StorageManager initialization finished");

        // Initialize WiFi.
        if (!WiFiManager::begin()) {
            LOG_WARNING("SYSTEM", "WiFi initialization failed");
        }

        // Initialize web server.
        if (!WebServerManager::begin()) {
            LOG_WARNING("SYSTEM", "Web server initialization failed");
        }

        initialized = true;

        LOG_INFO("SYSTEM", "System initialization complete");
    }

    void loop() {

        if (!initialized) {
            return;
        }

        WiFiManager::loop();
        WebServerManager::loop();
    }

    bool isInitialized() {
        return initialized;
    }

} // namespace SystemManager
