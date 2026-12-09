#include <Arduino.h>

#include "SystemManager.h"
#include "Logger.h"

void setup() {
    delay(5000);

    Logger::begin();

    LOG_ERROR("TEST", "Error test");
    LOG_WARNING("TEST", "Warning test");
    LOG_INFO("TEST", "Info test");
    LOG_DEBUG("TEST", "Debug test");

    SystemManager::begin();
}

void loop() {
    SystemManager::loop();
    delay(10);
}