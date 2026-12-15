
#pragma once

#include <Arduino.h>
#include <SPI.h>

namespace SDCardManager {

    /**
     * @brief Initializes the SD card manager using the display SPI instance.
     */
    bool begin(SPIClass& displaySPI);

    /**
     * @brief Checks for SD card insertion and removal.
     */
    void loop();

    /** Unmount the card and disable its power before Deep Sleep. */
    void prepareForSleep();

    bool isCardInserted();

    bool isMounted();

    uint64_t getCardSizeBytes();

    uint64_t getTotalBytes();

    uint64_t getUsedBytes();

} // namespace SDCardManager
