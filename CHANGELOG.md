# Changelog

All notable changes to this project are documented in this file.

## [0.8.0] - 2026-12-15

### Added
- Centralized ESP32-S3 power management with configurable Light Sleep and Deep Sleep.
- Configurable Light Sleep inactivity timeout and independent KEY0/KEY1/KEY2 wake sources.
- Configurable Deep Sleep trigger GPIO, hold duration, wake GPIO and timer wake-up.
- Wake-up reason logging with KEY names where the GPIO is assigned to a hardware key.
- Deep Sleep preparation for OTA, HTTP, Wi-Fi, optional battery monitoring and the SD card.
- PCF8563 RTC initialization, UTC time restoration and NTP synchronization.
- ArduinoOTA service management and progress/error logging.
- VSCodium tasks for USB/OTA build, upload and serial monitoring.
- Documentation of hardware configuration, setup, power management and AI development assistance.

### Changed
- Project version updated to 0.8.0.
- Wi-Fi defaults to on-demand startup.
- Serial log output is flushed through `Serial1` before sleep transitions.
- README and repository metadata prepared for a public GitHub release.

### Notes
- Battery monitoring remains disabled by default.
- Local OTA credentials and device-specific settings must be created in `secrets.ini` from `secrets.example.ini`.
- Hardware verification is performed on the physical reTerminal E1001; there is no automated hardware test suite.
