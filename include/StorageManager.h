
#pragma once

#include <Arduino.h>

namespace StorageManager {

    // Initialization
    bool begin();
    bool isAvailable();

    // Storage information
    size_t totalBytes();
    size_t usedBytes();
    size_t freeBytes();

    // File operations
    bool exists(const char* path);
    size_t fileSize(const char* path);
    bool readText(const char* path, String& content);
    bool writeText(const char* path, const char* content);
    bool appendText(const char* path, const char* content);
    bool remove(const char* path);

    // Directory operations
    bool createDirectory(const char* path);
    bool directoryExists(const char* path);
    bool listDirectory(const char* path, String& entries);

}
