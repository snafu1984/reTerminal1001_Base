
#include "SDCardManager.h"

#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include "Logger.h"

namespace {

// reTerminal E1001 SD card pin configuration.
constexpr uint8_t SD_EN_PIN = 16;
constexpr uint8_t SD_DET_PIN = 15;
constexpr uint8_t SD_CS_PIN = 14;

constexpr uint8_t SD_MISO_PIN = 8;

constexpr uint32_t SD_SPI_FREQUENCY = 400000;

constexpr unsigned long CHECK_INTERVAL_MS = 1000;

// Pointer to the SPI instance owned by Seeed_GFX2.
SPIClass* spiSD = nullptr;

bool initialized = false;
bool mounted = false;
bool lastCardPresent = false;
bool misoAttached = false;

unsigned long lastCheckMs = 0;

/**
 * @brief Prints directory contents recursively.
 */
void listDirectory(File& directory, uint8_t level = 0) {

    while (true) {

        File entry = directory.openNextFile();

        if (!entry) {
            break;
        }

        String indentation;

        for (uint8_t i = 0; i < level; i++) {
            indentation += "  ";
        }

        if (entry.isDirectory()) {

            LOG_INFO(
                "SD",
                "%s[DIR] %s",
                indentation.c_str(),
                entry.name()
            );

            listDirectory(entry, level + 1);

        } else {

            LOG_INFO(
                "SD",
                "%s[FILE] %s (%llu bytes)",
                indentation.c_str(),
                entry.name(),
                static_cast<unsigned long long>(entry.size())
            );
        }

        entry.close();
    }
}

/**
 * @brief Lists the contents of the root directory.
 */
void listRootDirectory() {

    File root = SD.open("/");

    if (!root) {
        LOG_ERROR("SD", "Failed to open root directory");
        return;
    }

    if (!root.isDirectory()) {
        LOG_ERROR("SD", "Root path is not a directory");
        root.close();
        return;
    }

    LOG_INFO("SD", "Listing root directory:");

    listDirectory(root);

    root.close();

    LOG_INFO("SD", "Directory listing completed");
}

/**
 * @brief Mounts the SD card filesystem.
 */
bool mountCard() {

    if (mounted) {
        return true;
    }

    if (spiSD == nullptr) {
        LOG_ERROR("SD", "Display SPI instance is unavailable");
        return false;
    }

    // Card detect is active LOW.
    if (digitalRead(SD_DET_PIN) != LOW) {
        LOG_WARNING("SD", "No SD card detected");
        return false;
    }

    LOG_INFO("SD", "Enabling SD card power");

    digitalWrite(SD_EN_PIN, HIGH);
    delay(200);

    // Ensure that the SD chip select is inactive before mounting.
    pinMode(SD_CS_PIN, OUTPUT);
    digitalWrite(SD_CS_PIN, HIGH);

    // Attach the SD card MISO signal to the existing display SPI bus.
    if (!misoAttached) {

        LOG_INFO("SD", "Attaching MISO to display SPI bus");

        if (!spiAttachMISO(spiSD->bus(), SD_MISO_PIN)) {
            LOG_ERROR("SD", "Could not attach MISO to display SPI bus");
            return false;
        }

        misoAttached = true;

        LOG_INFO("SD", "MISO attached successfully");
    }

    LOG_INFO(
        "SD",
        "Calling SD.begin() at %lu Hz",
        static_cast<unsigned long>(SD_SPI_FREQUENCY)
    );

    const bool success = SD.begin(
        SD_CS_PIN,
        *spiSD,
        SD_SPI_FREQUENCY
    );

    if (!success) {
        LOG_ERROR("SD", "SD.begin() failed");
        return false;
    }

    if (SD.cardType() == CARD_NONE) {

        LOG_ERROR("SD", "No SD card detected by SD driver");

        SD.end();

        return false;
    }

    mounted = true;

    LOG_INFO("SD", "SD card mounted successfully");

    LOG_INFO(
        "SD",
        "Card capacity: %llu MiB",
        static_cast<unsigned long long>(
            SD.cardSize() / (1024ULL * 1024ULL)
        )
    );

    LOG_INFO(
        "SD",
        "Filesystem capacity: %llu bytes",
        static_cast<unsigned long long>(SD.totalBytes())
    );

    LOG_INFO(
        "SD",
        "Used space: %llu bytes",
        static_cast<unsigned long long>(SD.usedBytes())
    );

    listRootDirectory();

    return true;
}

/**
 * @brief Unmounts the SD card filesystem.
 */
void unmountCard() {

    if (!mounted) {
        return;
    }

    LOG_INFO("SD", "Unmounting SD card");

    SD.end();

    // The SPI bus is shared with the display.
    // Never stop or deinitialize it here.

    mounted = false;

    LOG_INFO("SD", "SD card unmounted");
}

} // anonymous namespace

namespace SDCardManager {

bool begin(SPIClass& displaySPI) {

    if (initialized) {
        return true;
    }

    LOG_INFO("SD", "Initializing SD card manager");

    spiSD = &displaySPI;

    // Configure the card detection pin.
    pinMode(SD_DET_PIN, INPUT_PULLUP);

    // Configure SD card power.
    pinMode(SD_EN_PIN, OUTPUT);
    digitalWrite(SD_EN_PIN, HIGH);

    initialized = true;

    lastCardPresent = isCardInserted();
    lastCheckMs = millis();

    LOG_INFO(
        "SD",
        "Card detect level: %d",
        digitalRead(SD_DET_PIN)
    );

    if (lastCardPresent) {

        LOG_INFO("SD", "SD card detected at startup");

        if (!mountCard()) {
            LOG_WARNING("SD", "Initial SD card mount failed");
            // Keep the manager initialized.
            // loop() will retry mounting periodically.
        }

    } else {

        LOG_WARNING("SD", "No SD card detected at startup");

    }

    return true;
}

void loop() {

    if (!initialized) {
        return;
    }

    const unsigned long now = millis();

    if (now - lastCheckMs < CHECK_INTERVAL_MS) {
        return;
    }

    lastCheckMs = now;

    const bool cardPresent = isCardInserted();

    if (cardPresent != lastCardPresent) {

        lastCardPresent = cardPresent;

        if (cardPresent) {

            LOG_INFO("SD", "SD card inserted");

            if (!mountCard()) {
                LOG_WARNING("SD", "SD card mount failed after insertion");
            }

        } else {

            LOG_WARNING("SD", "SD card removed");

            unmountCard();

        }

        return;
    }

    // Retry mounting if a card is present but not mounted.
    if (cardPresent && !mounted) {

        LOG_WARNING("SD", "Retrying SD card mount");

        if (!mountCard()) {
            LOG_WARNING("SD", "SD card mount retry failed");
        }
    }
}

void prepareForSleep() {

    if (!initialized) {
        return;
    }

    if (mounted) {
        unmountCard();
    }

    digitalWrite(SD_EN_PIN, LOW);
    LOG_INFO("SD", "SD card power disabled for Deep Sleep");
}

bool isCardInserted() {
    return digitalRead(SD_DET_PIN) == LOW;
}

bool isMounted() {
    return mounted;
}

uint64_t getCardSizeBytes() {

    if (!mounted) {
        return 0;
    }

    return SD.cardSize();
}

uint64_t getTotalBytes() {

    if (!mounted) {
        return 0;
    }

    return SD.totalBytes();
}

uint64_t getUsedBytes() {

    if (!mounted) {
        return 0;
    }

    return SD.usedBytes();
}

} // namespace SDCardManager
