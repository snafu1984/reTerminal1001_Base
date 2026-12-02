#include <Arduino.h>

#include "SystemManager.h"

void setup() {
    SystemManager::begin();
}

void loop() {
    SystemManager::loop();

    delay(10);
}