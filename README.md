# reTerminal1001_Base

**Version:** 0.8.0  
**License:** MIT

A reusable PlatformIO foundation for applications running on the **Seeed Studio reTerminal E1001**.

The project separates reusable hardware and platform services from application-specific features. Applications such as an ePaper recipe display can build on this foundation instead of duplicating the core modules.

## Features

- Centralized configuration in `include/config.h`
- Typed configuration access through `ProjectConfig`
- Timestamped serial logging through a single Logger module
- System and hardware-button management
- Wi-Fi station and on-demand access-point operation
- HTTP setup interface and captive-portal DNS
- ArduinoOTA firmware updates
- LittleFS storage
- microSD card support using the display's shared SPI bus
- PCF8563 real-time clock with NTP synchronization
- Configurable Light Sleep and Deep Sleep
- Optional battery-voltage monitoring
- USB and OTA PlatformIO environments
- VSCodium task definitions for common build and upload operations

## Hardware and software baseline

| Item | Configuration |
|---|---|
| Board | Seeed Studio reTerminal E1001 |
| MCU | ESP32-S3 |
| Display | 7.5-inch ePaper, 800 × 480 pixels |
| Orientation | Landscape |
| Framework | Arduino |
| Build system | PlatformIO |
| Flash | 32 MB |
| PSRAM | OPI |
| Graphics library | [Seeed_GFX2](https://github.com/Seeed-Studio/Seeed_GFX2) |
| Filesystem | LittleFS |
| RTC | PCF8563 |
| SD card | Onboard microSD slot |

The PlatformIO board identifier is `seeed-xiao-esp32-s3-sense`. The project uses the Seeed Studio PlatformIO board platform.

## Repository layout

```text
reTerminal1001_Base/
├── .vscode/
│   ├── extensions.json       # Recommended editor extension
│   └── tasks.json             # Build, upload and monitor tasks
├── include/
│   ├── config.h               # Main user configuration
│   ├── ProjectConfig.h        # Typed configuration interface
│   ├── Logger.h
│   ├── SystemManager.h
│   ├── ButtonManager.h
│   ├── WiFiManager.h
│   ├── WebServerManager.h
│   ├── OTAManager.h
│   ├── DisplayManager.h
│   ├── StorageManager.h
│   ├── SDCardManager.h
│   ├── RTCManager.h
│   ├── BatteryManager.h
│   ├── PowerManager.h
│   └── WebPages.h
├── src/                      # Module implementations
├── partitions.csv
├── platformio.ini
├── secrets.example.ini
├── CHANGELOG.md
├── LICENSE
└── README.md
```

Local credentials (`secrets.ini`), generated build output, IDE-specific local state and diagnostic logs are intentionally excluded from version control.

## Implemented modules

### Logger

The Logger provides centralized serial diagnostics:

- ERROR, WARNING, INFO and DEBUG levels
- Millisecond timestamps
- Module tags and formatted messages
- Configurable log verbosity

Use `LOG_ERROR`, `LOG_WARNING`, `LOG_INFO` and `LOG_DEBUG` rather than writing directly to a serial port from manager modules. The logger uses `Serial1` on the configured UART pins.

### SystemManager

SystemManager coordinates module initialization and the regular application update cycle. It initializes the logger, storage, buttons, Wi-Fi, web server, display and the enabled optional modules.

The regular loop services the SD card, battery monitor, Wi-Fi, OTA, RTC/NTP, buttons and web server. Display updates are only performed when the displayed status changes. PowerManager runs last so normal module work is completed before a sleep transition is considered.

### ButtonManager

The E1001 buttons are active-low and use external pull-up resistors.

| Button | GPIO | Current function |
|---|---:|---|
| KEY0 | GPIO3 | Deep Sleep request / wake-up by default |
| KEY1 | GPIO4 | Part of the Wi-Fi toggle gesture |
| KEY2 | GPIO5 | Part of the Wi-Fi toggle gesture |

Holding KEY1 and KEY2 simultaneously for 2 seconds toggles Wi-Fi in on-demand mode. Button debounce and long-press timings are configurable.

### WiFiManager

WiFiManager supports three startup policies:

- `WIFI_START_DISABLED`: Wi-Fi remains off after boot.
- `WIFI_START_ENABLED`: Wi-Fi is enabled during startup.
- `WIFI_START_ON_DEMAND`: Wi-Fi remains off until requested.

The default is on-demand. Holding KEY1 and KEY2 simultaneously for the configured long-press interval enables or disables Wi-Fi.

Saved station credentials are stored using the ESP32 Preferences/NVS facility. If no saved credentials are available, or a station connection times out, the manager can start a setup access point. The setup AP name and password are configured in `include/config.h`.

**Security note:** The default setup access point password is empty, which creates an open access point. Set a suitable password before deploying the device in an environment where untrusted people may be nearby. WPA2 passwords must contain at least 8 characters.

### WebServerManager

The web server provides the Wi-Fi setup interface and status/network-scan endpoints. It starts the HTTP server on port 80 when a station or setup access-point interface is available. In setup AP mode, a DNS captive portal redirects clients to the setup page.

### OTAManager

OTAManager provides firmware updates through the ESP32 ArduinoOTA service.

- OTA starts when a Wi-Fi station connection is available.
- The service stops when the station connection is lost or Wi-Fi is disabled.
- Update progress is logged in 10-percent increments.
- A successful firmware update restarts the device.

The first firmware installation and recovery from an unusable image must be performed over USB. OTA requires a compatible OTA-enabled firmware already running on the device and network connectivity between the development computer and the E1001.

OTA settings are supplied through the local `secrets.ini` file and PlatformIO build flags. Do not commit real OTA passwords or device-specific IP addresses.

### DisplayManager

DisplayManager initializes the E1001 ePaper panel through Seeed_GFX2. It provides basic display operations and a status screen used by the base project. The display is refreshed only when relevant status information changes.

### StorageManager

StorageManager provides file and directory operations on LittleFS. The filesystem is mounted using the partition label `spiffs`. Automatic formatting on mount failure is deliberately disabled to avoid accidental data loss.

### SDCardManager

SDCardManager controls the onboard microSD slot and uses the SPI instance provided by Seeed_GFX2. It handles card detection, power control, mounting, unmounting, filesystem information and file operations.

The current tested setup uses a 16 GB FAT32 card. Card detection, mounting, directory listing, file operations and runtime removal/reinsertion have been exercised on the physical E1001.

The SD card is unmounted and powered down before Deep Sleep.

### RTCManager

RTCManager supports the onboard PCF8563 real-time clock.

- I²C address: `0x51`
- SDA: GPIO19
- SCL: GPIO20
- The hardware RTC and system clock use UTC.
- On startup, a valid RTC value restores the ESP32 system clock.
- When Wi-Fi is connected, NTP synchronization updates the system clock and writes the synchronized time back to the RTC.
- Local time formatting uses the configured POSIX timezone string, including automatic daylight-saving-time transitions.

The default timezone is configured for Germany (`CET` / `CEST`).

### BatteryManager

BatteryManager optionally measures the onboard battery voltage using the E1001 measurement circuit and ADC. The measurement circuit is powered only while sampling to reduce unnecessary consumption.

The state-of-charge percentage is an estimate based on a voltage calibration curve; it is not a coulomb-counted capacity measurement.

Battery monitoring is **disabled by default** (`CONFIG_BATTERY_MONITOR_ENABLED = 0`). Enable it in `include/config.h` when the feature is required.

### PowerManager

PowerManager coordinates ESP32-S3 Light Sleep and Deep Sleep.

**Light Sleep**

- Starts automatically after the configured inactivity timeout.
- Is only considered while Wi-Fi is disabled and network services are inactive.
- KEY0, KEY1 and KEY2 can be selected independently as wake-up sources.
- Preserves the running application state.
- Button debouncing is reinitialized after wake-up.
- The serial log is flushed before sleep so the entry message is visible before the CPU suspends.

**Deep Sleep**

- Is requested by holding the configured trigger GPIO for the configured duration, then releasing it.
- Wakes on the configured GPIO or, when enabled, after the configured timer duration.
- Restarts the firmware after wake-up.
- Reports whether the wake-up was caused by the configured button or timer.

Before Deep Sleep, PowerManager stops OTA, HTTP and Wi-Fi services, powers down the battery measurement circuit when enabled, and unmounts/powers down the SD card when enabled. The ePaper retains its last image. The PCF8563 RTC continues to keep time independently.

All sleep options are configurable in `include/config.h`.

#### Power management settings

| Setting | Default | Description |
|---|---:|---|
| `CONFIG_POWER_MANAGER_ENABLED` | `1` | Master power-management switch |
| `CONFIG_LIGHT_SLEEP_ENABLED` | `1` | Enable automatic Light Sleep |
| `CONFIG_LIGHT_SLEEP_IDLE_TIMEOUT_MS` | `60000` | Idle timeout before Light Sleep (60 seconds) |
| `CONFIG_LIGHT_SLEEP_WAKEUP_KEY0` | `1` | Allow KEY0 to wake from Light Sleep |
| `CONFIG_LIGHT_SLEEP_WAKEUP_KEY1` | `1` | Allow KEY1 to wake from Light Sleep |
| `CONFIG_LIGHT_SLEEP_WAKEUP_KEY2` | `1` | Allow KEY2 to wake from Light Sleep |
| `CONFIG_DEEP_SLEEP_ENABLED` | `1` | Enable manual Deep Sleep |
| `CONFIG_DEEP_SLEEP_TRIGGER_PIN` | `CONFIG_BUTTON_KEY0_PIN` | GPIO held to request Deep Sleep |
| `CONFIG_DEEP_SLEEP_TRIGGER_HOLD_MS` | `2000` | Required hold duration (2 seconds) |
| `CONFIG_DEEP_SLEEP_WAKEUP_PIN` | `CONFIG_BUTTON_KEY0_PIN` | GPIO that wakes from Deep Sleep |
| `CONFIG_DEEP_SLEEP_TIMER_ENABLED` | `1` | Enable timer wake-up |
| `CONFIG_DEEP_SLEEP_DURATION_SEC` | `1800` | Deep Sleep timer duration (30 minutes) |

All button inputs are active-low. The Deep Sleep GPIO wake source uses ESP32-S3 EXT0 and therefore must be assigned to an RTC-capable GPIO. The default KEY0 / GPIO3 is RTC-capable. Check the ESP32-S3 pin capabilities before selecting a different GPIO.

## Flash partition layout

The project uses a custom partition table for 32 MB Flash.

| Partition | Type | Size |
|---|---|---:|
| NVS | System data | 20 KB |
| OTA data | OTA metadata | 8 KB |
| app0 | Firmware slot 0 | 8 MB |
| app1 | Firmware slot 1 | 8 MB |
| spiffs | LittleFS storage | 15.94 MiB |

The partition table is defined in `partitions.csv`. LittleFS is mounted explicitly using the label `spiffs`.

## Getting started

### 1. Install the toolchain

Install:

- Visual Studio Code or VSCodium
- PlatformIO IDE extension
- Git

The `.vscode/extensions.json` file recommends the PlatformIO extension.

### 2. Clone the repository

```bash
git clone <your-repository-url>
cd reTerminal1001_Base
```

### 3. Create the local secrets file

The PlatformIO configuration loads `secrets.ini`. Create it from the example:

```bash
cp secrets.example.ini secrets.ini
```

Edit `secrets.ini` and set:

- `ota_password`: a unique OTA password
- `ota_ip`: the current IP address of your reTerminal E1001
- `ota_port`: keep this consistent with `CONFIG_OTA_PORT` (default `3232`)

`secrets.ini` is excluded by `.gitignore`. Never commit this file or publish its contents.

### 4. Review the project configuration

Review `include/config.h` before building. It contains the project version, Wi-Fi startup policy, setup AP settings, optional hardware modules, RTC settings, button assignments and power-management parameters.

### 5. Build and upload over USB

```bash
pio run -e usb
pio run -e usb -t upload
pio device monitor -e usb
```

The USB upload port is currently configured as `/dev/cu.usbserial-110` in `platformio.ini`. Change `upload_port` and `monitor_port` to match your computer if necessary.

### 6. Build and upload over OTA

OTA requires compatible firmware already installed and the device connected to the same reachable network.

```bash
pio run -e ota
pio run -e ota -t upload
```

Update `ota_ip` in your local `secrets.ini` whenever the device IP address changes.

## VSCodium tasks

The repository includes these tasks in `.vscode/tasks.json`:

| Task | Action |
|---|---|
| `Clean + Compile USB` | Clean and compile the USB environment |
| `Clean + Compile OTA` | Clean and compile the OTA environment |
| `Upload USB + Monitor` | Upload over USB, then open the USB serial monitor |
| `Upload OTA` | Upload firmware over Wi-Fi |
| `Upload OTA + Monitor` | Upload over Wi-Fi, then open the USB serial monitor |

Run a task using **Cmd + Shift + P → Tasks: Run Task** (macOS).

The OTA monitor task intentionally opens the USB serial monitor: firmware is transferred over Wi-Fi, while diagnostic output continues over the USB serial connection.

## Configuration reference

`include/config.h` is the central location for compile-time project settings. `include/ProjectConfig.h` exposes commonly used values as typed constants in the `ProjectConfig` namespace.

Configuration areas include:

- Project name and semantic version
- Serial diagnostics and log verbosity
- Wi-Fi startup policy and setup AP
- OTA service options
- Display geometry
- Button GPIO assignments and timings
- LittleFS and SD card support
- PCF8563 RTC, NTP servers and timezone
- Light Sleep and Deep Sleep behavior
- Battery measurement pins, sampling and calibration

A new firmware build and upload are required after changing compile-time settings.

## Verification status

The following functions have been exercised on the physical reTerminal E1001 during development:

- PlatformIO compilation and USB firmware upload
- Centralized serial logging
- Wi-Fi startup modes, including on-demand activation and button-controlled toggling
- Wi-Fi station connection and setup access point
- HTTP setup server and OTA service
- Successful OTA firmware upload
- LittleFS mounting and persistence across restarts
- Display initialization and status screen rendering
- SD card detection, shared SPI operation, mounting and filesystem access
- SD card file operations and runtime removal/reinsertion
- PCF8563 detection, RTC time restoration and NTP synchronization
- Light Sleep entry and wake-up through hardware buttons
- Deep Sleep entry and wake-up through the configured button

Battery monitoring is implemented but disabled by default. Feature availability can depend on the selected compile-time configuration and the connected hardware.

There is no automated hardware test suite. Builds and hardware verification should be repeated after changes to the board platform, framework, libraries, partition table or power-management behavior.

## Release history

See [CHANGELOG.md](CHANGELOG.md) for release notes.

## Acknowledgements and development assistance

The project direction, hardware integration, configuration choices and on-device testing were carried out by the project maintainer.

**ChatGPT (OpenAI) was used as an AI-assisted development tool** during this work. Assistance included architecture discussions, implementation support, code review, troubleshooting compiler and runtime issues, and preparing project documentation.

AI assistance is acknowledged transparently; final design decisions, integration, verification on the physical hardware and responsibility for the project remain with the maintainer.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
