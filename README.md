# reTerminal1001_Base

A reusable PlatformIO foundation for applications running on the Seeed Studio reTerminal E1001.

The purpose of this repository is to separate reusable hardware and platform services from application-specific features. Projects such as the recipe display should build on this foundation rather than duplicate its core modules.

## Project goals

- Keep hardware access behind small, focused manager classes.
- Centralize user-adjustable settings.
- Keep normal operation independent of Wi-Fi.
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

The current PlatformIO board identifier is `seeed-xiao-esp32-s3-sense`, based on the previously successful prototype configuration.

The project uses the Seeed Studio PlatformIO platform and the Arduino framework. The display driver is integrated through the DisplayManager and Seeed_GFX2.

## Repository layout

```text
reTerminal1001_Base/
├── platformio.ini
├── partitions.csv
├── config.h
├── README.md
├── LICENSE
├── .gitignore
├── include/
│   ├── ButtonManager.h
│   ├── Logger.h
│   ├── ProjectConfig.h
│   ├── StorageManager.h
│   ├── SystemManager.h
│   ├── WiFiManager.h
│   └── WebServerManager.h
└── src/
    ├── ButtonManager.cpp
    ├── Logger.cpp
    ├── StorageManager.cpp
    ├── SystemManager.cpp
    ├── WiFiManager.cpp
    ├── WebServerManager.cpp
    └── main.cpp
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

### ButtonManager

The ButtonManager reads KEY1 (GPIO4) and KEY2 (GPIO5). Holding both buttons
simultaneously for 2 seconds generates one Wi-Fi toggle request. The inputs are
active-low and use the E1001's external pull-up resistors. SystemManager handles
the request and calls WiFiManager to enable or disable Wi-Fi.

### WiFiManager

The WiFiManager handles wireless network initialization and connection management.

The startup behavior can be configured to:

- Start Wi-Fi disabled
- Enable Wi-Fi during startup
- Enable Wi-Fi on demand

### WebServerManager

The WebServerManager provides the HTTP server infrastructure.

The current implementation starts an HTTP server on port 80.

### DisplayManager

The DisplayManager drives the integrated 7.5-inch monochrome ePaper display of the reTerminal E1001 through Seeed_GFX2. It currently provides initialization, clearing, and a Hello World startup screen with firmware and network information. SystemManager supplies the status data and redraws the screen only when the network state changes.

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

Update `upload_port` in the `[env:ota]` section of `platformio.ini` if the device's IP address changes.

## Configuration

`config.h` is the central location for project-level compile-time settings.

`include/ProjectConfig.h` exposes commonly used values as typed constants in the `ProjectConfig` namespace.

Current configuration areas:

- Project name and version
- Serial diagnostics and log verbosity
- Wi-Fi startup policy
- Wi-Fi access point settings
- OTA defaults
- Display geometry
- Button GPIO assignments and timing defaults
- LittleFS support

The default Wi-Fi startup policy is currently `WIFI_START_ENABLED`. Change `CONFIG_WIFI_START_MODE` in `config.h` to select a different startup behavior.

Do not commit passwords, API keys, or other credentials. Add local credential files to `.gitignore` before introducing them into the project.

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
10. [ ] Test the KEY1 + KEY2 long-press Wi-Fi toggle on the physical E1001.
11. [ ] Extend OTA handling and diagnostics.
12. [ ] Add further documentation and usage examples.
13. [ ] Tag a stable base release for use by application projects.

## Current status

**Version:** 0.1.0

**Status:** Core infrastructure implemented and partially verified on the physical device.

Verified functionality:

- PlatformIO compilation and USB upload
- Serial logging with all configured log levels
- Wi-Fi connection management
- HTTP server initialization
- Custom 32 MB Flash partition layout
- LittleFS initialization and mounting
- LittleFS persistence across device restarts
- DisplayManager initialization and Hello World screen

ButtonManager is implemented; the physical long-press Wi-Fi toggle still needs testing.

The project is intended to serve as a reusable foundation for future applications running on the reTerminal E1001.