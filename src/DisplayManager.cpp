
#include "DisplayManager.h"

#include <Seeed_GFX.h>
#include <bus/Bus_SPI.h>

#include "Logger.h"
#include "ProjectConfig.h"

namespace {

    // Select the integrated monochrome ePaper display of the reTerminal E1001.
    Seeed_GFX display;

    bool initialized = false;

    constexpr uint16_t COLOR_BLACK = TFT_BLACK;
    constexpr uint16_t COLOR_WHITE = TFT_WHITE;

    constexpr int16_t MARGIN_LEFT = 40;
    constexpr int16_t HEADER_Y = 38;
    constexpr int16_t SUBTITLE_Y = 105;
    constexpr int16_t DIVIDER_Y = 160;
    constexpr int16_t INFO_START_Y = 205;
    constexpr int16_t INFO_LINE_SPACING = 48;

    /**
     * @brief Draws a compact battery icon and percentage in the top-right corner.
     */
    void drawBatteryIndicator(uint8_t percent) {

        // Keep the indicator within the header area and away from the title.
        constexpr int16_t ICON_WIDTH = 25;
        constexpr int16_t ICON_HEIGHT = 13;
        constexpr int16_t RIGHT_MARGIN = 40;
        constexpr int16_t TEXT_GAP = 9;
        constexpr int16_t TEXT_WIDTH = 52;

        const int16_t textX = display.width() - RIGHT_MARGIN - TEXT_WIDTH;
        const int16_t iconX = textX - TEXT_GAP - ICON_WIDTH - 3;
        const int16_t iconY = HEADER_Y + 7;

        // Battery outline and terminal.
        display.drawRect(iconX, iconY, ICON_WIDTH, ICON_HEIGHT, COLOR_BLACK);
        display.fillRect(
            iconX + ICON_WIDTH,
            iconY + 4,
            3,
            5,
            COLOR_BLACK
        );

        // Draw the fill level inside the outline.
        const uint8_t clampedPercent = percent > 100 ? 100 : percent;
        const int16_t fillWidth =
            static_cast<int16_t>((ICON_WIDTH - 4) * clampedPercent / 100);

        if (fillWidth > 0) {
            display.fillRect(
                iconX + 2,
                iconY + 2,
                fillWidth,
                ICON_HEIGHT - 4,
                COLOR_BLACK
            );
        }

        display.setTextFont(1);
        display.setTextSize(2);
        display.setTextColor(COLOR_BLACK, COLOR_WHITE);
        display.drawString(String(clampedPercent) + "%", textX, HEADER_Y + 3);
    }

    /**
     * @brief Draws one line of information using the standard built-in font.
     */
    void drawInfoLine(const String& text, int16_t y) {

        display.setTextFont(1);
        display.setTextSize(2);
        display.setTextColor(COLOR_BLACK, COLOR_WHITE);
        display.drawString(text, MARGIN_LEFT, y);
    }

    /**
     * @brief Performs a full ePaper refresh and logs any reported error.
     */
    bool refreshDisplay() {

        const GfxResult result = display.refresh();

        if (!result) {
            LOG_ERROR("DISPLAY", "Display refresh failed: %s", result.message);
            return false;
        }

        LOG_DEBUG("DISPLAY", "Display refresh completed");

        return true;
    }

} // anonymous namespace

namespace DisplayManager {

    bool begin() {

        if (initialized) {
            return true;
        }

        LOG_INFO("DISPLAY", "Initializing reTerminal E1001 display");

        // The product profile configures the E1001 board, bus and ePaper panel.
        if (!display.begin(Seeed_Product::reTerminal_E1001)) {

            const GfxResult result = display.lastResult();

            LOG_ERROR(
                "DISPLAY",
                "Display initialization failed: %s",
                result.message
            );

            return false;
        }

        initialized = true;

        LOG_INFO(
            "DISPLAY",
            "Display initialized: %d x %d",
            display.width(),
            display.height()
        );

        return true;
    }

    SPIClass* getSPIInstance() {

        if (!initialized) {
            LOG_ERROR(
                "DISPLAY",
                "Cannot access SPI before display initialization"
            );

            return nullptr;
        }

        // Obtain the SPI bus configured by Seeed_GFX2.
        IBus& displayBus = display.panel().driver().bus();

        Bus_SPI& spiBus = static_cast<Bus_SPI&>(displayBus);

        SPIClass* spi = spiBus.spiInstance();

        if (spi == nullptr) {
            LOG_ERROR("DISPLAY", "Display SPI instance is unavailable");
            return nullptr;
        }

        LOG_INFO("DISPLAY", "Display SPI instance successfully obtained");

        return spi;
    }

    bool clear() {

        if (!initialized) {
            LOG_WARNING(
                "DISPLAY",
                "Cannot clear display before initialization"
            );

            return false;
        }

        display.fillScreen(COLOR_WHITE);

        return refreshDisplay();
    }

    bool showHelloWorld(const Status& status) {

        if (!initialized) {
            LOG_WARNING(
                "DISPLAY",
                "Cannot draw before display initialization"
            );

            return false;
        }

        // Start with a clean white frame buffer.
        display.fillScreen(COLOR_WHITE);

        // Main heading.
        display.setTextFont(1);
        display.setTextSize(4);
        display.setTextColor(COLOR_BLACK, COLOR_WHITE);
        display.drawString("Hello World! OTA Test SUCCESS", MARGIN_LEFT, HEADER_Y);

        // Show the battery state when a valid measurement is available.
        if (status.batteryAvailable) {
            drawBatteryIndicator(status.batteryPercent);
        }

        // Project name.
        display.setTextSize(2);
        display.drawString(ProjectConfig::name, MARGIN_LEFT, SUBTITLE_Y);

        // Header separator.
        display.drawFastHLine(
            MARGIN_LEFT,
            DIVIDER_Y,
            display.width() - (MARGIN_LEFT * 2),
            COLOR_BLACK
        );

        // Firmware information.
        drawInfoLine(
            String("Firmware: ") + status.firmwareVersion,
            INFO_START_Y
        );

        // Network state.
        drawInfoLine(
            String("Wi-Fi: ") + status.networkStatus,
            INFO_START_Y + INFO_LINE_SPACING
        );

        // Show the active network name when one is available.
        if (!status.networkName.isEmpty()) {

            const String label = status.accessPointActive
                ? "Access Point: "
                : "SSID: ";

            drawInfoLine(
                label + status.networkName,
                INFO_START_Y + (INFO_LINE_SPACING * 2)
            );
        }

        // The IP address belongs to the active interface.
        if (!status.ipAddress.isEmpty()) {

            const String label = status.accessPointActive
                ? "AP IP: "
                : "IP Address: ";

            drawInfoLine(
                label + status.ipAddress,
                INFO_START_Y + (INFO_LINE_SPACING * 3)
            );

        } else {

            drawInfoLine(
                "IP Address: unavailable",
                INFO_START_Y + (INFO_LINE_SPACING * 3)
            );
        }

        return refreshDisplay();
    }

    bool isInitialized() {
        return initialized;
    }

} // namespace DisplayManager
