# reTerminal1001_Base

A reusable PlatformIO foundation for applications running on the Seeed Studio reTerminal E1001.

The purpose of this repository is to separate reusable hardware and platform services from application-specific features. Projects such as the recipe display should build on this foundation rather than duplicate its core modules.

## Project goals

- Keep hardware access behind small, focused manager classes.
- Centralize user-adjustable settings.
- Keep normal operation independent of Wi-Fi.
- Make optional hardware features configurable.
- Make modules reusable across multiple E1001 applications.
- Add hardware-dependent code incrementally and verify it on the device.
- Keep application-specific features out of this base repository.

## Hardware and software baseline

- Seeed Studio reTerminal E1001
- ESP32-S3
- 7.5-inch ePaper display, 800 × 480 pixels
- Landscape orientation
- Arduino framework
- PlatformIO
- OPI PSRAM configuration
- 32 MB Flash configuration
- LittleFS filesystem
- Onboard microSD card slot

The current PlatformIO board identifier is `seeed-xiao-esp32-s3-sense`, based on the previously successful prototype configuration.

The project uses the Seeed Studio PlatformIO platform and the Arduino framework. The display driver is integrated through the DisplayManager and Seeed_GFX2.

## Repository layout

```text
reTerminal1001_Base/

├── platformio.ini
├── partitions.csv
├── README.md
├── LICENSE
├── .gitignore
├── include/
│   ├── BatteryManager.h
│   ├── ButtonManager.h
│   ├── config.h
│   ├── DisplayManager.h
│   ├── Logger.h
│   ├── OTAManager.h
│   ├── ProjectConfig.h
│   ├── RTCManager.h
│   ├── SDCardManager.h
│   ├── StorageManager.h
│   ├── SystemManager.h
│   ├── WebPages.h
│   ├── WebServerManager.h
│   └── WiFiManager.h
└── src/
    ├── BatteryManager.cpp
    ├── ButtonManager.cpp
    ├── DisplayManager.cpp
    ├── Logger.cpp
    ├── OTAManager.cpp
    ├── RTCManager.cpp
    ├── main.cpp
    ├── SDCardManager.cpp
    ├── StorageManager.cpp
    ├── SystemManager.cpp
    ├── WebServerManager.cpp
    └── WiFiManager.cpp
```

## Implemented modules

### Logger

The Logger module provides centralized serial logging with:

- Log levels: ERROR, WARNING, INFO and DEBUG
- Timestamps
- Module tags
- Formatted messages
- Configurable log verbosity

Use the `LOG_ERROR`, `LOG_WARNING`, `LOG_INFO` and `LOG_DEBUG` macros rather than writing directly to `Serial` from manager modules.

### SystemManager

The SystemManager coordinates initialization and regular operation of the system modules.

It currently initializes:

- Logger
- StorageManager
- ButtonManager
- WiFiManager
- WebServerManager
- DisplayManager
- SDCardManager (optional)
- BatteryManager (optional)
- RTCManager (optional)

It also coordinates Wi-Fi state changes requested by the ButtonManager and provides system status information to the DisplayManager.

Optional hardware modules are controlled centrally through compile-time configuration.

### ButtonManager

The ButtonManager reads KEY1 (GPIO4) and KEY2 (GPIO5). Holding both buttons simultaneously for 2 seconds generates one Wi-Fi toggle request.

The inputs are active-low and use the E1001's external pull-up resistors. SystemManager handles the request and calls WiFiManager to enable or disable Wi-Fi.

The long-press gesture has been verified on the physical E1001.

### WiFiManager

The WiFiManager handles wireless network initialization and connection management.

The startup behavior can be configured to:

- Start Wi-Fi disabled
- Enable Wi-Fi during startup
- Enable Wi-Fi on demand

The on-demand mode starts with Wi-Fi disabled. A long press of KEY1 and KEY2 enables Wi-Fi. A second long press disables it again.

When Wi-Fi is enabled, the manager attempts to connect using the stored credentials. The setup access point is available as a fallback if no connection can be established.

The always-enabled and on-demand startup modes have been tested successfully on the physical E1001.

### WebServerManager

The WebServerManager provides the HTTP server infrastructure.

The current implementation starts an HTTP server on port 80 when a Wi-Fi network interface is available.

The server is stopped when Wi-Fi is disabled. The manager also supports operation while the device is connected through its setup access point.

### OTAManager

The OTAManager provides wireless firmware updates through the ESP32 ArduinoOTA service.

OTA starts automatically when the device has an active Wi-Fi station connection. It is stopped when the station connection is lost or Wi-Fi is disabled. After a later station reconnection, the manager starts OTA again. The service is independent of the HTTP WebServerManager.

OTA settings are supplied through the project-root `secrets.ini` file and PlatformIO build flags:

| Setting | Source | Description |
|---|---|---|
| OTA password | `secrets.ini` / `secrets.ota_password` | Shared authentication password for firmware and uploader |
| OTA device IP | `secrets.ini` / `secrets.ota_ip` | Address used by PlatformIO for the upload |
| OTA port | `secrets.ini` / `secrets.ota_port` | Port used by ArduinoOTA and the PlatformIO uploader |
| OTA hostname | `include/config.h` / `CONFIG_OTA_HOSTNAME` | Device hostname advertised for OTA |
| OTA enable | `include/config.h` / `CONFIG_OTA_ENABLED` | Enable or disable OTA |

The `secrets.ini` file is located beside `platformio.ini`. It currently contains development values/placeholders. Do not commit a real production password or other private deployment credentials to a public repository. Before publishing the repository, replace any real credentials with placeholders and decide whether the real local file should be ignored by Git.

The common PlatformIO build flags pass the same OTA password and port to both the USB and OTA firmware builds. This is important: the first OTA-capable firmware can be installed over USB, and subsequent firmware can be uploaded over Wi-Fi without changing the OTA authentication settings.

The manager makes only one startup attempt per active Wi-Fi connection. If the password is empty, it logs one error and does not retry continuously. A new attempt is made after the Wi-Fi station connection is lost and subsequently restored.

The manager logs update start, progress in 10-percent steps, completion and errors. The ESP32 restarts automatically after a successful firmware update.

OTA requires a compatible OTA-capable firmware already installed on the device and a network path between the development computer and the E1001. The first installation, or recovery from an unusable firmware image, must be performed over USB.


### DisplayManager

The DisplayManager drives the integrated 7.5-inch monochrome ePaper display of the reTerminal E1001 through Seeed_GFX2.

It currently provides initialization, clearing, and a Hello World startup screen with firmware and network information. When battery monitoring is enabled and a valid measurement is available, a compact battery icon and the estimated state of charge are shown in the top-right corner.

SystemManager supplies the status data and redraws the screen when the network state, IP address, or displayed battery percentage changes. Battery measurements run on their configured interval, but the ePaper is not refreshed for every measurement: a refresh occurs only when the displayed integer percentage changes or the first valid reading becomes available.

The DisplayManager also provides access to the SPI instance used by the display controller. This SPI instance can be shared with the SDCardManager.

### StorageManager

The StorageManager provides a centralized interface for filesystem operations using LittleFS.

Current functionality includes:

- Mounting and checking filesystem availability
- Retrieving total, used and free storage space
- Checking whether files and directories exist
- Reading and writing text files
- Appending text to files
- Removing files
- Creating directories
- Listing directory contents

LittleFS is mounted using the dedicated `spiffs` partition defined in `partitions.csv`.

The filesystem is initialized without automatic formatting. This prevents accidental data loss if mounting fails.

The current partition layout reserves approximately 16 MB for LittleFS.

### BatteryManager

The BatteryManager measures the onboard battery voltage and estimates the state of charge (SoC). It is optional and can be enabled or disabled through `CONFIG_BATTERY_MONITOR_ENABLED` in `include/config.h`.

The manager uses the E1001 battery measurement circuit:

| Function | GPIO |
|---|---:|
| Battery measurement enable (`BAT_EN`) | GPIO21 |
| Battery ADC input (`VBAT_ADC`) | GPIO1 |

The measurement circuit is enabled only while taking a reading. The ADC is configured for 12-bit resolution and 11 dB attenuation. The ADC pin voltage is converted to battery voltage using the onboard 1:2 voltage divider. Each reading averages 20 samples by default, after a 100 ms settling period. Measurements are performed at the interval configured by `CONFIG_BATTERY_UPDATE_INTERVAL_MS` (currently 5 minutes in this project snapshot).

The state-of-charge estimate uses the voltage calibration curve carried over from the previous E1001 ESPHome configuration, with linear interpolation between calibration points. This is a voltage-based estimate, not a direct measurement of remaining battery capacity. Actual SoC can vary with load, temperature, battery age and cell condition. The curve should be validated against measurements on the physical device before relying on the percentage as an accurate capacity indicator.

The latest values are available through the BatteryManager interface:

- `BatteryManager::getVoltage()` - battery voltage in volts
- `BatteryManager::getStateOfCharge()` - estimated SoC in percent
- `BatteryManager::getAdcMillivolts()` - ADC input voltage in millivolts
- `BatteryManager::getRawAverage()` - averaged raw ADC reading
- `BatteryManager::isAvailable()` - whether a measurement has completed

When `CONFIG_BATTERY_MONITOR_ENABLED` is set to `1`, the DisplayManager shows the estimated state of charge in the top-right corner after the first valid battery measurement. Set the option to `0` to disable both battery measurement and its display indicator.

When battery monitoring is disabled, BatteryManager is not initialized or called from the main update loop, and its GPIO pins are not configured.

### RTCManager

The RTCManager controls the onboard PCF8563 real-time clock and synchronizes the ESP32 system clock using NTP whenever Wi-Fi is connected. RTC support is optional and can be enabled or disabled through `CONFIG_RTC_ENABLED` in `include/config.h`.

The E1001 hardware connections are:

| Function | GPIO / Address |
|---|---:|
| I²C SDA | GPIO19 |
| I²C SCL | GPIO20 |
| PCF8563 address | `0x51` |
| Backup battery | CR1220 |

At startup, the manager probes the PCF8563 and checks its voltage-low (VL) flag. If the stored date is valid, it restores the ESP32 system clock from the RTC before Wi-Fi initialization. When Wi-Fi becomes connected, SNTP starts using the configured NTP servers. Each successful NTP synchronization updates the hardware RTC.

The RTC and system clock store UTC. Local timezone conversion should be applied by the application when formatting a date/time for display. The PCF8563 stores a two-digit year; this implementation accepts dates from 2024 through 2099. If the RTC is missing or its VL flag indicates unreliable time, the system waits for NTP and can still keep time while powered.

NTP servers can be changed in `include/config.h` using `CONFIG_NTP_SERVER_1`, `CONFIG_NTP_SERVER_2` and `CONFIG_NTP_SERVER_3`. The default servers are `pool.ntp.org`, `time.google.com` and `time.cloudflare.com`.

The RTC manager provides the current UTC time through `RTCManager::getUtcTime()`, the Unix timestamp through `RTCManager::getUnixTime()`, and status methods for RTC availability, time validity and NTP synchronization.

### SDCardManager

The SDCardManager handles the onboard microSD card slot.

SD card support is optional and can be enabled or disabled through `CONFIG_SD_CARD_ENABLED` in `include/config.h`.

Current functionality includes:

- Detecting card presence
- Enabling SD card power
- Mounting and unmounting the card
- Retrieving card type and capacity
- Retrieving filesystem capacity and used space
- Listing files and directories in the root directory
- Monitoring card presence during operation
- Automatically mounting the card after insertion
- Automatically unmounting the card after removal

The current hardware pin assignment is:

| Function | GPIO |
|---|---:|
| SD power enable | GPIO16 |
| Card detect (active LOW) | GPIO15 |
| SD chip select | GPIO14 |
| SPI MOSI | GPIO9 |
| SPI MISO | GPIO8 |
| SPI SCK | GPIO7 |

**Important SPI implementation detail:**

The SD card uses the SPI instance already initialized by Seeed_GFX2 for the ePaper display.

The SDCardManager obtains this instance through the display driver and attaches the SD card's MISO pin to the shared SPI bus. It does not create a separate SPIClass instance.

Using a separate SPI instance caused SD initialization to hang during earlier tests. Reusing the display's SPI instance resolved this issue.

The SD card is initialized at 400 kHz. A 16 GB FAT32 card has been successfully detected, mounted and read on the physical E1001.

The following SD card operations have been verified on the physical device:

- Mounting and unmounting
- Reading directory contents
- Creating files
- Writing file contents
- Reading and verifying file contents
- Appending data to existing files
- Deleting files
- Removing and reinserting the card during operation
- Automatically mounting the card again after reinsertion

The file operation tests were performed as temporary diagnostic tests. The corresponding test code has been removed from the normal SDCardManager implementation.

When SD card support is disabled, the SDCardManager is not initialized or called from the main update loop. No SD card detection, power control or additional SD SPI configuration is performed.

## Flash partition layout

The project uses a custom partition table configured for 32 MB Flash.

| Partition | Type | Size |
|---|---|---:|
| NVS | System data | 20 KB |
| OTA data | OTA metadata | 8 KB |
| app0 | Firmware slot 0 | 8 MB |
| app1 | Firmware slot 1 | 8 MB |
| spiffs | LittleFS storage | 15.94 MiB |

The partition table is defined in `partitions.csv`.

The LittleFS partition uses the label `spiffs` and is mounted explicitly by the StorageManager.

## Optional hardware configuration

Optional hardware features are controlled in `include/config.h`.

| Setting | Default | Description |
|---|---:|---|
| `CONFIG_USE_LITTLEFS` | `1` | Enable LittleFS storage |
| `CONFIG_SD_CARD_ENABLED` | `1` | Enable onboard microSD support |
| `CONFIG_BATTERY_MONITOR_ENABLED` | `1` | Enable onboard battery monitoring |

Set an option to `0` to disable the corresponding module. A new firmware build and upload are required after changing a compile-time setting. Battery measurement pins, sampling parameters and divider multiplier can also be adjusted through the related `CONFIG_BATTERY_*` settings in `config.h`.

## Build and upload

Build the USB environment:

```bash
pio run -e usb
```

Upload over USB:

```bash
pio run -e usb -t upload
```

Open the serial monitor:

```bash
pio device monitor -e usb
```

Build the OTA environment:

```bash
pio run -e ota
```

Upload over OTA (requires compatible firmware already running on the device):

```bash
pio run -e ota -t upload
```

The OTA upload IP address, port and authentication password are read from `secrets.ini` in the project root. Update `ota_ip` when the device receives a different address. The file is loaded by PlatformIO through `extra_configs`. The common build flags ensure that USB and OTA firmware builds contain the same OTA password and port.

## Configuration

`include/config.h` is the central location for project-level compile-time settings.

`include/ProjectConfig.h` exposes commonly used values as typed constants in the `ProjectConfig` namespace.

Current configuration areas:

- Project name and version
- Serial diagnostics and log verbosity
- Wi-Fi startup policy
- Wi-Fi access point settings
- OTA service and hostname in `include/config.h`; OTA password, upload IP and port in the project-root `secrets.ini`
- Display geometry
- Button GPIO assignments and timing defaults
- LittleFS support
- Optional SD card support
- Optional PCF8563 RTC and NTP server settings

### Wi-Fi startup mode

The default Wi-Fi startup policy is currently `WIFI_START_ON_DEMAND`.

Change `CONFIG_WIFI_START_MODE` in `include/config.h` to select a different startup behavior.

Available modes:

| Setting | Value | Behavior |
|---|---:|---|
| `WIFI_START_DISABLED` | 0 | Wi-Fi remains disabled after startup |
| `WIFI_START_ENABLED` | 1 | Wi-Fi starts during initialization |
| `WIFI_START_ON_DEMAND` | 2 | Wi-Fi starts only when requested |

In on-demand mode, holding KEY1 and KEY2 simultaneously for 2 seconds toggles Wi-Fi.

### LittleFS configuration

LittleFS can be enabled or disabled through `CONFIG_USE_LITTLEFS`.

```cpp
#ifndef CONFIG_USE_LITTLEFS
#define CONFIG_USE_LITTLEFS 1
#endif
```

### SD card configuration

SD card support can be enabled or disabled through `CONFIG_SD_CARD_ENABLED`.

```cpp
#ifndef CONFIG_SD_CARD_ENABLED
#define CONFIG_SD_CARD_ENABLED 1
#endif
```

Set the value to `1` to enable SD card support or `0` to disable it.

When disabled:

- SDCardManager is not initialized.
- SDCardManager is not called from the main update loop.
- The card-detect pin is not queried.
- SD card power is not enabled.
- No SD-specific SPI configuration is performed.

This is a compile-time setting. A new firmware build and upload are required after changing it.

### Credentials

The project currently includes a development `secrets.ini` with a placeholder OTA password and the current test-device address. Keep placeholders in any public example. Never publish a real OTA password, Wi-Fi password, API key or other private credential. If you use real credentials locally, keep the real `secrets.ini` out of version control and provide a placeholder `secrets.example.ini` instead.

## Development roadmap

1. [x] Establish the PlatformIO project skeleton.
2. [x] Implement the hardware-independent Logger module.
3. [x] Implement SystemManager.
4. [x] Implement WiFiManager.
5. [x] Implement WebServerManager.
6. [x] Implement StorageManager with LittleFS support.
7. [x] Define and verify the custom Flash partition layout.
8. [x] Implement the DisplayManager and verify the Hello World screen on the physical E1001.
9. [x] Implement ButtonManager gesture detection and SystemManager Wi-Fi toggle handling.
10. [x] Test the KEY1 + KEY2 long-press Wi-Fi toggle on the physical E1001.
11. [x] Implement SDCardManager and verify SD card detection, mounting and directory reading.
12. [x] Add compile-time configuration for optional SD card support.
13. [x] Verify system startup with SD card support enabled.
14. [x] Verify system startup with SD card support disabled.
15. [x] Verify Wi-Fi on-demand operation with SD card support enabled and disabled.
16. [x] Test SD card removal and reinsertion during operation.
17. [x] Test file creation, writing, reading, appending and deletion on the SD card.
18. [x] Implement ArduinoOTA service management and diagnostics.
19. [x] Verify OTA firmware upload on the physical E1001.
20. [ ] Add further documentation and usage examples.
21. [ ] Tag a stable base release for use by application projects.

## Current status

**Version:** 0.1.0

**License:** MIT License

**Status:** Core infrastructure implemented and successfully verified in several areas on the physical device.

Verified functionality:

- PlatformIO compilation and USB upload
- Serial logging with all configured log levels
- Wi-Fi connection management
- Wi-Fi on-demand mode, including the KEY1 + KEY2 long-press toggle
- Wi-Fi always-enabled startup mode
- HTTP server initialization and operation
- Custom 32 MB Flash partition layout
- LittleFS initialization and mounting
- LittleFS persistence across device restarts
- DisplayManager initialization and Hello World screen
- SD card detection and power control
- Shared SPI bus operation between Seeed_GFX2 and the SD card
- SD card mounting and filesystem access
- Reading and listing the SD card root directory
- SD card file creation, writing, reading, appending and deletion
- SD card removal and reinsertion during operation
- Automatic unmounting after card removal
- Automatic remounting after card reinsertion
- System startup with SD card support enabled
- System startup with SD card support disabled
- Wi-Fi on-demand operation with both SD card configurations

The SD card integration has been tested with a 16 GB FAT32 card. Card detection, filesystem access, file operations and runtime removal/reinsertion have been verified successfully.

The temporary file operation test code has been removed from the normal runtime implementation.

The project is intended to serve as a reusable foundation for future applications running on the reTerminal E1001.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.