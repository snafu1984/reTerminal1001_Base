# reTerminal1001_Base

A reusable PlatformIO foundation for applications running on the Seeed Studio reTerminal E1001.

The purpose of this repository is to separate reusable hardware and platform services from application-specific features. Projects such as the recipe display should build on this foundation rather than duplicate their core modules.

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

The project uses the Seeed Studio PlatformIO platform and the Arduino framework.

Display-specific drivers and dependencies will be integrated with the DisplayManager when display functionality is implemented and tested.

## Repository layout

```text
reTerminal1001_Base/
├── platformio.ini
├── partitions.csv
├── README.md
├── LICENSE
├── .gitignore
├── include/
│   ├── config.h
│   ├── Logger.h
│   ├── ProjectConfig.h
│   ├── StorageManager.h
│   ├── SystemManager.h
│   ├── WiFiManager.h
│   ├── WebServerManager.h
│   └── WebPages.h
└── src/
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
- WiFiManager
- WebServerManager

The SystemManager also coordinates the regular module loop.

### WiFiManager

The WiFiManager handles wireless network initialization and connection management.

The startup behavior can be configured to:

- `WIFI_START_DISABLED`: Keep Wi-Fi disabled during startup.
- `WIFI_START_ENABLED`: Enable Wi-Fi during startup.
- `WIFI_START_ON_DEMAND`: Enable Wi-Fi when explicitly requested.

Wi-Fi connection settings, access point configuration and connection timeout are defined in `config.h`.

### WebServerManager

The WebServerManager provides the HTTP server and captive portal infrastructure.

Current functionality includes:

- HTTP server on port 80
- DNS handling for the captive portal
- Web-based Wi-Fi configuration interface
- Web pages defined separately in `WebPages.h`
- Starting and stopping the HTTP server and DNS service

The web interface provides the infrastructure for configuring network access without requiring changes to the firmware.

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

The two application partitions provide the flash layout required for future OTA firmware updates.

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

Upload over OTA (requires compatible OTA firmware already running on the device):

```bash
pio run -e ota -t upload
```

Update `upload_port` in the `[env:ota]` section of `platformio.ini` if the device's IP address changes.

**Note:** The PlatformIO OTA upload environment is configured, but an OTA update service within the application firmware has not yet been implemented.

## Configuration

`include/config.h` is the central location for project-level compile-time settings.

`include/ProjectConfig.h` exposes commonly used values as typed constants in the `ProjectConfig` namespace.

Current configuration areas:

- Project name and version
- Serial diagnostics and log verbosity
- Startup delay
- Wi-Fi startup policy
- Wi-Fi access point settings
- Wi-Fi connection timeout
- OTA configuration defaults
- Display geometry and orientation
- Button GPIO assignments and timing defaults
- LittleFS support

The default Wi-Fi startup policy is currently `WIFI_START_ENABLED`. Change `CONFIG_WIFI_START_MODE` in `config.h` to select a different startup behavior.

Do not commit passwords, API keys, or other credentials. Add local credential files to `.gitignore` before introducing them into the project.

## Development roadmap

1. [x] Establish the PlatformIO project skeleton.
2. [x] Implement the hardware-independent Logger module.
3. [x] Implement SystemManager.
4. [x] Implement WiFiManager.
5. [x] Implement WebServerManager with captive portal support.
6. [x] Implement StorageManager with LittleFS support.
7. [x] Define and verify the custom Flash partition layout.
8. [ ] Implement and test the DisplayManager on the physical E1001.
9. [ ] Implement the ButtonManager and button event handling.
10. [ ] Implement an OTA update service in the application firmware.
11. [ ] Extend diagnostics and add usage examples.
12. [ ] Tag a stable base release for use by application projects.

## Current status

**Version:** 0.1.0

**Status:** Core infrastructure implemented and partially verified on the physical device.

Verified functionality:

- PlatformIO compilation and USB upload
- Serial logging with all configured log levels
- Wi-Fi connection management
- HTTP server initialization
- Captive portal and web-based Wi-Fi configuration infrastructure
- Custom 32 MB Flash partition layout
- LittleFS initialization and mounting
- LittleFS persistence across device restarts

Display and button functionality are still planned.

The project is intended to serve as a reusable foundation for future applications running on the reTerminal E1001.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.