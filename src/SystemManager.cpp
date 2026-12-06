#include "SystemManager.h"

#include "Logger.h"
#include "ProjectConfig.h"
#include "StorageManager.h"
#include "WiFiManager.h"

namespace {

    bool initialized = false;

}

namespace SystemManager {

    void begin() {

        if (initialized) {
            return;
        }

        // Initialize the logging system first.
        Logger::begin();

        LOG_INFO("SYSTEM", "Starting %s v%s",
                 ProjectConfig::name,
                 ProjectConfig::version);

        LOG_INFO("SYSTEM", "Display configuration: %ux%u, %s",
                 static_cast<unsigned int>(ProjectConfig::displayWidth),
                 static_cast<unsigned int>(ProjectConfig::displayHeight),
                 ProjectConfig::displayLandscape
                     ? "Landscape"
                     : "Portrait");

        LOG_INFO("SYSTEM", "WiFi start mode: %u",
                 static_cast<unsigned int>(ProjectConfig::wifiStartMode));

        // Additional module initialization will be added here.

        // Initialize the storage system.
        if (!StorageManager::begin()) {
            LOG_WARNING("SYSTEM", "Storage is not available");
        }

        // Initialize the Wi-Fi manager.
        if (!WiFiManager::begin()) {
            LOG_WARNING("SYSTEM", "Wi-Fi manager initialization failed");
        }

        initialized = true;

        LOG_INFO("SYSTEM", "System initialization complete");
    }

    void loop() {

        if (!initialized) {
            return;
        }

        // Periodic module updates will be added here.
        WiFiManager::loop();
    }

    bool isInitialized() {
        return initialized;
    }

}