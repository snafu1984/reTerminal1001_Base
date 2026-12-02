/*
 * main.cpp - application entry point
 *
 * Keep this file intentionally small. It coordinates application startup,
 * while dedicated manager classes own individual responsibilities such as
 * display handling, buttons, networking, and persistent storage.
 *
 * Hardware initialization will be added in small, testable steps after the
 * physical reTerminal E1001 is available.
 */

#include <Arduino.h>
#include "ProjectConfig.h"
#include "Logger.h"

void setup() {
    Logger::begin();

    LOG_INFO("APP", "%s version %s starting",
             ProjectConfig::name,
             ProjectConfig::version);

    LOG_INFO("APP", "Display geometry: %u x %u",
             ProjectConfig::displayWidth,
             ProjectConfig::displayHeight);

    LOG_DEBUG("APP", "Button GPIOs: KEY0=%u, KEY1=%u, KEY2=%u",
              ProjectConfig::key0Pin,
              ProjectConfig::key1Pin,
              ProjectConfig::key2Pin);

    LOG_INFO("APP", "Wi-Fi startup mode: %u",
             ProjectConfig::wifiStartMode);
}

void loop() {
    // The base application has no periodic work yet.
    // Manager initialization and application tasks will be introduced later.
    delay(1000);
}
