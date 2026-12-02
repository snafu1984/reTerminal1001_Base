#pragma once

#include <Arduino.h>

namespace StorageManager {

    /**
     * @brief Initializes the configured storage backend.
     * @return True if the storage backend is available.
     */
    bool begin();

    /**
     * @brief Returns whether the storage backend is available.
     */
    bool isAvailable();

    /**
     * @brief Checks whether a file exists.
     */
    bool exists(const char* path);

    /**
     * @brief Reads a text file into the provided String.
     */
    bool readText(const char* path, String& content);

    /**
     * @brief Creates or overwrites a text file.
     */
    bool writeText(const char* path, const char* content);

    /**
     * @brief Appends text to an existing or new file.
     */
    bool appendText(const char* path, const char* content);

    /**
     * @brief Removes a file.
     */
    bool remove(const char* path);

}