/*
 * Logger.cpp - centralized logging implementation
 *
 * All serial logging is implemented here. Other modules should use Logger.h
 * and must not depend on the formatting details used by this implementation.
 */

#include "Logger.h"

#include <cstdarg>
#include <cstdio>

namespace {

    // The default threshold is taken from config.h.
    Logger::Level activeLevel =
        static_cast<Logger::Level>(CONFIG_LOG_LEVEL);

    // Keep individual log messages bounded in memory.
    // Messages longer than this buffer are truncated safely by vsnprintf().
    constexpr size_t LOG_MESSAGE_BUFFER_SIZE = 256;

    const char* levelToString(Logger::Level level) {
        switch (level) {
            case Logger::Level::Error:
                return "ERROR";
            case Logger::Level::Warning:
                return "WARN ";
            case Logger::Level::Info:
                return "INFO ";
            case Logger::Level::Debug:
                return "DEBUG";
            case Logger::Level::None:
            default:
                return "NONE ";
        }
    }

    bool isValidLevel(Logger::Level level) {
        return static_cast<uint8_t>(level) <=
               static_cast<uint8_t>(Logger::Level::Debug);
    }

} // namespace

namespace Logger {

    void begin() {
#if CONFIG_SERIAL_DEBUG
        Serial.begin(CONFIG_SERIAL_BAUD);

        // Do not block indefinitely if no serial monitor is connected.
        const unsigned long startTime = millis();
        while (!Serial && (millis() - startTime < 3000UL)) {
            delay(10);
        }

        log(Level::Info, "Logger",
            "Logger initialized (threshold: %s)",
            levelToString(activeLevel));
#endif
    }

    void setLevel(Level level) {
        if (!isValidLevel(level)) {
            return;
        }

        activeLevel = level;
        log(Level::Info, "Logger", "Log level changed to %s",
            levelToString(activeLevel));
    }

    Level getLevel() {
        return activeLevel;
    }

    void log(Level level, const char* tag, const char* format, ...) {
#if CONFIG_SERIAL_DEBUG
        if (level == Level::None ||
            static_cast<uint8_t>(level) >
                static_cast<uint8_t>(activeLevel) ||
            format == nullptr) {
            return;
        }

        char message[LOG_MESSAGE_BUFFER_SIZE];

        va_list args;
        va_start(args, format);
        vsnprintf(message, sizeof(message), format, args);
        va_end(args);

        const char* safeTag = (tag != nullptr && tag[0] != '\0')
                                  ? tag
                                  : "APP";

        Serial.printf("[%10lu] [%s] [%s] ",
                      static_cast<unsigned long>(millis()),
                      levelToString(level),
                      safeTag);
        Serial.println(message);
#else
        // Avoid unused-parameter warnings in builds without serial logging.
        (void)level;
        (void)tag;
        (void)format;
#endif
    }

} // namespace Logger
