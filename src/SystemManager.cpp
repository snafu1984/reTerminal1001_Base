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

        // Initialize the logging system first.
        Logger::begin();

        #if CONFIG_STARTUP_DELAY_MS > 0
        delay(CONFIG_STARTUP_DELAY_MS);
        #endif

        LOG_INFO("SYSTEM", "Logger startup test");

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

    // Initialize the web server and captive portal.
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

}