
#include "StorageManager.h"

#include "Logger.h"
#include "config.h"

#if CONFIG_USE_LITTLEFS
#include <LittleFS.h>
#include <cstring>
#endif

namespace {

    bool available = false;

#if CONFIG_USE_LITTLEFS

    /**
     * @brief Validates an absolute filesystem path.
     *
     * Rejects empty paths and parent directory references.
     */
    bool isValidPath(const char* path) {

        if (path == nullptr || path[0] != '/') {
            return false;
        }

        const char* segment = path;

        while (*segment != '\0') {

            while (*segment == '/') {
                ++segment;
            }

            const char* end = segment;

            while (*end != '\0' && *end != '/') {
                ++end;
            }

            const size_t length = end - segment;

            if (length == 2 &&
                segment[0] == '.' &&
                segment[1] == '.') {
                return false;
            }

            segment = end;
        }

        return true;
    }

#endif

}

namespace StorageManager {

    // -------------------------------------------------------------------------
    // Initialization
    // -------------------------------------------------------------------------

    bool begin() {

#if !CONFIG_USE_LITTLEFS

        LOG_INFO("STORAGE", "LittleFS is disabled");
        available = false;
        return false;

#else

        if (available) {
            return true;
        }

        LOG_INFO("STORAGE", "Mounting LittleFS partition 'spiffs'");

        // Explicitly mount the partition named "spiffs".
        // Do not format automatically if mounting fails.
        if (!LittleFS.begin(false, "/littlefs", 10, "spiffs")) {

            LOG_ERROR("STORAGE", "Failed to mount LittleFS");
            available = false;
            return false;
        }

        available = true;

        LOG_INFO("STORAGE", "LittleFS initialized successfully");
        LOG_INFO("STORAGE", "Total: %u bytes, Used: %u bytes",
                 static_cast<unsigned>(LittleFS.totalBytes()),
                 static_cast<unsigned>(LittleFS.usedBytes()));

        return true;

#endif
    }

    bool isAvailable() {
        return available;
    }

    // -------------------------------------------------------------------------
    // Storage information
    // -------------------------------------------------------------------------

    size_t totalBytes() {

#if !CONFIG_USE_LITTLEFS
        return 0;
#else
        return available ? LittleFS.totalBytes() : 0;
#endif
    }

    size_t usedBytes() {

#if !CONFIG_USE_LITTLEFS
        return 0;
#else
        return available ? LittleFS.usedBytes() : 0;
#endif
    }

    size_t freeBytes() {

#if !CONFIG_USE_LITTLEFS
        return 0;
#else
        if (!available) {
            return 0;
        }

        const size_t total = LittleFS.totalBytes();
        const size_t used = LittleFS.usedBytes();

        return total >= used ? total - used : 0;
#endif
    }

    // -------------------------------------------------------------------------
    // File operations
    // -------------------------------------------------------------------------

    bool exists(const char* path) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        return false;
#else
        if (!available || !isValidPath(path)) {
            return false;
        }

        return LittleFS.exists(path);
#endif
    }

    size_t fileSize(const char* path) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        return 0;
#else
        if (!available || !isValidPath(path)) {
            return 0;
        }

        File file = LittleFS.open(path, "r");

        if (!file || file.isDirectory()) {
            return 0;
        }

        const size_t size = file.size();
        file.close();

        return size;
#endif
    }

    bool readText(const char* path, String& content) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        (void)content;
        return false;
#else
        if (!available || !isValidPath(path)) {
            return false;
        }

        File file = LittleFS.open(path, "r");

        if (!file || file.isDirectory()) {
            LOG_WARNING("STORAGE", "Cannot open file for reading: %s", path);
            return false;
        }

        const size_t expected = file.size();

        content = "";
        content.reserve(expected);

        while (file.available()) {
            const int value = file.read();

            if (value < 0) {
                break;
            }

            content += static_cast<char>(value);
        }

        file.close();

        if (content.length() != expected) {
            LOG_ERROR("STORAGE", "Incomplete read: %s", path);
            content = "";
            return false;
        }

        return true;
#endif
    }

    bool writeText(const char* path, const char* content) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        (void)content;
        return false;
#else
        if (!available || !isValidPath(path) || content == nullptr) {
            return false;
        }

        File file = LittleFS.open(path, "w");

        if (!file) {
            LOG_ERROR("STORAGE", "Cannot open file for writing: %s", path);
            return false;
        }

        const size_t expected = strlen(content);
        const size_t written = file.print(content);

        file.flush();
        file.close();

        if (written != expected) {
            LOG_ERROR("STORAGE", "Incomplete write: %s", path);
            return false;
        }

        return true;
#endif
    }

    bool appendText(const char* path, const char* content) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        (void)content;
        return false;
#else
        if (!available || !isValidPath(path) || content == nullptr) {
            return false;
        }

        File file = LittleFS.open(path, "a");

        if (!file) {
            LOG_ERROR("STORAGE", "Cannot open file for appending: %s", path);
            return false;
        }

        const size_t expected = strlen(content);
        const size_t written = file.print(content);

        file.flush();
        file.close();

        if (written != expected) {
            LOG_ERROR("STORAGE", "Incomplete append: %s", path);
            return false;
        }

        return true;
#endif
    }

    bool remove(const char* path) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        return false;
#else
        if (!available || !isValidPath(path)) {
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
#endif
    }

    // -------------------------------------------------------------------------
    // Directory operations
    // -------------------------------------------------------------------------

    bool createDirectory(const char* path) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        return false;
#else
        if (!available || !isValidPath(path)) {
            return false;
        }

        if (directoryExists(path)) {
            return true;
        }

        if (!LittleFS.mkdir(path)) {
            LOG_ERROR("STORAGE", "Failed to create directory: %s", path);
            return false;
        }

        LOG_INFO("STORAGE", "Directory created: %s", path);

        return true;
#endif
    }

    bool directoryExists(const char* path) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        return false;
#else
        if (!available || !isValidPath(path)) {
            return false;
        }

        File directory = LittleFS.open(path, "r");

        if (!directory) {
            return false;
        }

        const bool isDirectory = directory.isDirectory();
        directory.close();

        return isDirectory;
#endif
    }

    bool listDirectory(const char* path, String& entries) {

#if !CONFIG_USE_LITTLEFS
        (void)path;
        (void)entries;
        return false;
#else
        if (!available || !isValidPath(path)) {
            return false;
        }

        File directory = LittleFS.open(path, "r");

        if (!directory || !directory.isDirectory()) {
            LOG_WARNING("STORAGE", "Cannot open directory: %s", path);
            return false;
        }

        entries = "";

        File entry = directory.openNextFile();

        while (entry) {

            if (entry.isDirectory()) {
                entries += entry.name();
                entries += "/";
            } else {
                entries += entry.name();
            }

            entries += "\n";

            entry.close();
            entry = directory.openNextFile();
        }

        directory.close();

        return true;
#endif
    }

} // namespace StorageManager
