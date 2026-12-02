#pragma once

/*
 * Logger.h - centralized logging interface
 *
 * Modules should use this interface instead of writing directly to Serial.
 * This keeps log formatting, filtering, and output handling in one place.
 *
 * Example:
 *   LOG_INFO("WiFiManager", "Wi-Fi startup mode: %u", mode);
 *   LOG_ERROR("StorageManager", "Failed to mount filesystem");
 *
 * The logger currently writes to the Arduino serial interface. Its public
 * interface is intentionally small so that additional output backends can be
 * introduced later without changing every manager.
 */

#include <Arduino.h>
#include "../config.h"

namespace Logger {

    // Severity levels, ordered from least to most verbose.
    // A configured level includes messages of that severity and all more
    // important severities. For example, WARNING also shows ERROR messages.
    enum class Level : uint8_t {
        None    = LOG_LEVEL_NONE,
        Error   = LOG_LEVEL_ERROR,
        Warning = LOG_LEVEL_WARNING,
        Info    = LOG_LEVEL_INFO,
        Debug   = LOG_LEVEL_DEBUG
    };

    // Initialize the logger and the serial output.
    // When CONFIG_SERIAL_DEBUG is disabled, this function does nothing.
    void begin();

    // Change the active log threshold at runtime.
    // This does not modify the compile-time default in config.h.
    void setLevel(Level level);

    // Return the currently active log threshold.
    Level getLevel();

    // Write a formatted log message.
    // The tag should identify the module that produced the message.
    void log(Level level, const char* tag, const char* format, ...);

} // namespace Logger

// Convenience macros keep call sites concise and make the severity explicit.
// The tag is a short module name, for example "DisplayManager".
#define LOG_ERROR(tag, format, ...) \
    Logger::log(Logger::Level::Error, tag, format, ##__VA_ARGS__)

#define LOG_WARNING(tag, format, ...) \
    Logger::log(Logger::Level::Warning, tag, format, ##__VA_ARGS__)

#define LOG_INFO(tag, format, ...) \
    Logger::log(Logger::Level::Info, tag, format, ##__VA_ARGS__)

#define LOG_DEBUG(tag, format, ...) \
    Logger::log(Logger::Level::Debug, tag, format, ##__VA_ARGS__)
