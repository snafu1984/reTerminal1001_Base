/*
 * main.cpp - Arduino entry point
 *
 * SystemManager owns module initialization and the regular update cycle.
 */

#include <Arduino.h>

#include "ProjectConfig.h"
#include "SystemManager.h"

void setup() {
    // Allow the USB serial connection to become available during development.
    delay(ProjectConfig::startupDelayMs);

    // SystemManager initializes the Logger before emitting application logs.
    SystemManager::begin();
}

void loop() {
    SystemManager::loop();
    delay(10);
}
