#include "StorageManager.h"

#include <LittleFS.h>

#include "Logger.h"
#include "ProjectConfig.h"
#include <cstring>

namespace {

    bool available = false;

}

namespace StorageManager {

    bool begin() {

        if (available) {
            return true;
        }

        if (!ProjectConfig::littleFsEnabled) {
            LOG_INFO("STORAGE", "LittleFS is disabled");
            return false;
        }

        // Do not format automatically if mounting fails.
        if (!LittleFS.begin(false)) {
            LOG_ERROR("STORAGE", "Failed to mount LittleFS");
            return false;
        }

        available = true;

        LOG_INFO("STORAGE", "LittleFS initialized successfully");

        return true;
    }

    bool isAvailable() {
        return available;
    }

    bool exists(const char* path) {

        if (!available || path == nullptr) {
            return false;
        }

        return LittleFS.exists(path);
    }

    bool readText(const char* path, String& content) {

        if (!available || path == nullptr) {
            return false;
        }

        File file = LittleFS.open(path, "r");

        if (!file || file.isDirectory()) {
            LOG_WARNING("STORAGE", "Cannot open file for reading: %s", path);
            return false;
        }

        content = file.readString();
        file.close();

        return true;
    }

    bool writeText(const char* path, const char* content) {

        if (!available || path == nullptr || content == nullptr) {
            return false;
        }

        File file = LittleFS.open(path, "w");

        if (!file) {
            LOG_ERROR("STORAGE", "Cannot open file for writing: %s", path);
            return false;
        }

        const size_t expected = strlen(content);
        const size_t written = file.print(content);

        file.close();

        if (written != expected) {
            LOG_ERROR("STORAGE", "Incomplete write: %s", path);
            return false;
        }

        return true;
    }

    bool appendText(const char* path, const char* content) {

        if (!available || path == nullptr || content == nullptr) {
            return false;
        }

        File file = LittleFS.open(path, "a");

        if (!file) {
            LOG_ERROR("STORAGE", "Cannot open file for appending: %s", path);
            return false;
        }

        const size_t expected = strlen(content);
        const size_t written = file.print(content);

        file.close();

        if (written != expected) {
            LOG_ERROR("STORAGE", "Incomplete append: %s", path);
            return false;
        }

        return true;
    }

    bool remove(const char* path) {

        if (!available || path == nullptr) {
            return false;
        }

        if (!LittleFS.exists(path)) {
            return false;
        }

        if (!LittleFS.remove(path)) {
            LOG_ERROR("STORAGE", "Failed to remove file: %s", path);
            return false;
        }

        return true;
    }

}