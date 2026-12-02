/*
 * main.cpp - application entry point
 *
 * Keep this file intentionally small. It should coordinate the application
 * lifecycle, while dedicated manager classes own individual responsibilities
 * such as display handling, buttons, networking, and persistent storage.
 *
 * The current implementation only reports the configured project settings
 * over the serial interface. Hardware initialization will be added in small,
 * testable steps after the physical reTerminal E1001 is available.
 */

#include <Arduino.h>
#include "ProjectConfig.h"

void setup() {
#if CONFIG_SERIAL_DEBUG
    Serial.begin(ProjectConfig::serialBaud);

    // Wait briefly for the USB serial interface to become available.
    // The timeout prevents startup from blocking indefinitely when no monitor
    // is connected.
    const unsigned long serialStart = millis();
    while (!Serial && (millis() - serialStart < 3000)) {
        delay(10);
    }
#endif

#if CONFIG_SERIAL_DEBUG
    Serial.println();
    Serial.println("========================================");
    Serial.printf("%s - version %s\n",
                  ProjectConfig::name,
                  ProjectConfig::version);
    Serial.println("reTerminal E1001 Base starting");
    Serial.println("----------------------------------------");

    Serial.printf("Display resolution: %u x %u\n",
                  ProjectConfig::displayWidth,
                  ProjectConfig::displayHeight);

    Serial.printf("Button GPIOs: KEY0=%u, KEY1=%u, KEY2=%u\n",
                  ProjectConfig::key0Pin,
                  ProjectConfig::key1Pin,
                  ProjectConfig::key2Pin);

    Serial.printf("Wi-Fi startup mode: %u\n",
                  ProjectConfig::wifiStartMode);

    Serial.printf("Log level: %u\n", ProjectConfig::logLevel);
    Serial.println("========================================");
#endif
}

void loop() {
    // The base application has no periodic work yet.
    // Manager initialization and application tasks will be introduced later.
    delay(1000);
}
