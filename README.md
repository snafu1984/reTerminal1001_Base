# reTerminal1001_Base

A reusable PlatformIO foundation for applications running on the Seeed Studio
reTerminal E1001.

The purpose of this repository is to separate reusable hardware and platform
services from application-specific features. Projects such as the recipe
display should build on this foundation rather than duplicate its core modules.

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

The current PlatformIO board identifier is `seeed-xiao-esp32-s3-sense`, based
on the previously successful prototype configuration. Confirm the board
definition and memory settings against the exact hardware revision when the
device is available.

The E1001 display driver and Seeed_GFX2 dependency are intentionally not part
of the initial skeleton. They will be introduced with the DisplayManager and
verified on the physical device.

## Repository layout

```text
reTerminal1001_Base/
├── platformio.ini
├── config.h
├── README.md
├── .gitignore
├── include/
│   ├── Logger.h
│   └── ProjectConfig.h
└── src/
    ├── Logger.cpp
    └── main.cpp
```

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

Update `upload_port` in the `[env:ota]` section of `platformio.ini` if the
device's IP address changes.

## Configuration

`config.h` is the central location for project-level compile-time settings.
`include/ProjectConfig.h` exposes commonly used values as typed constants in
the `ProjectConfig` namespace.

Current configuration areas:

- Project name and version
- Serial diagnostics and log verbosity
- Wi-Fi startup policy
- OTA defaults
- Display geometry
- Button GPIO assignments and timing defaults
- Planned LittleFS support

The `Logger` module provides centralized serial logging with severity levels,
timestamps, module tags, formatted messages, and runtime threshold changes.
Use the `LOG_ERROR`, `LOG_WARNING`, `LOG_INFO`, and `LOG_DEBUG` macros rather
than writing directly to `Serial` from manager modules.

The default Wi-Fi startup policy is `WIFI_START_DISABLED`. This is deliberate:
the base project should remain useful without a network connection.

Do not commit passwords, API keys, or other credentials. Add local credential
files to `.gitignore` before introducing them into the project.

## Development roadmap

1. Establish and verify the PlatformIO project skeleton.
2. Implement the hardware-independent Logger module.
3. Implement and test the DisplayManager on the physical E1001.
4. Implement the ButtonManager and button event handling.
5. Implement WiFiManager with explicit startup and on-demand policies.
6. Implement StorageManager and verify the filesystem/partition setup.
7. Add OTA handling, diagnostics, and documentation.
8. Tag a stable base release for use by application projects.

## Current status

**Version:** 0.1.0  
**Status:** Initial project skeleton and Logger module; USB compilation must be verified for this revision.

Hardware-dependent modules are intentionally pending until the physical device
is available for testing.
