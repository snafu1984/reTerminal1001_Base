#include "OTAManager.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <cstring>

#include "Logger.h"
#include "ProjectConfig.h"

namespace {

    bool running = false;

    // Prevent repeated initialization attempts while the same Wi-Fi
    // connection remains active (for example, when configuration is invalid).
    bool startAttemptedForConnection = false;

    uint8_t lastProgressBucket = 255;

    void configureCallbacks() {

        ArduinoOTA.onStart([]() {
            lastProgressBucket = 255;

            const char* updateType =
                ArduinoOTA.getCommand() == U_FLASH ? "firmware" : "filesystem";

            LOG_INFO("OTA", "Update started (%s)", updateType);
        });

        ArduinoOTA.onEnd([]() {
            LOG_INFO("OTA", "Update completed; restarting device");
        });

        ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
            if (total == 0) {
                return;
            }

            const uint8_t percent = static_cast<uint8_t>(
                (static_cast<uint64_t>(progress) * 100ULL) / total
            );

            // Report progress in 10-percent steps to keep serial output concise.
            const uint8_t bucket = percent / 10;

            if (bucket != lastProgressBucket) {
                lastProgressBucket = bucket;
                LOG_INFO("OTA", "Update progress: %u%%", percent);
            }
        });

        ArduinoOTA.onError([](ota_error_t error) {
            switch (error) {
                case OTA_AUTH_ERROR:
                    LOG_ERROR("OTA", "Authentication failed");
                    break;

                case OTA_BEGIN_ERROR:
                    LOG_ERROR("OTA", "Could not begin update");
                    break;

                case OTA_CONNECT_ERROR:
                    LOG_ERROR("OTA", "Connection error during update");
                    break;

                case OTA_RECEIVE_ERROR:
                    LOG_ERROR("OTA", "Firmware data receive error");
                    break;

                case OTA_END_ERROR:
                    LOG_ERROR("OTA", "Could not finalize update");
                    break;

                default:
                    LOG_ERROR("OTA", "Unknown OTA error: %u",
                              static_cast<unsigned int>(error));
                    break;
            }
        });
    }

} // anonymous namespace

namespace OTAManager {

    bool begin() {

        if (running) {
            return true;
        }

        if (!ProjectConfig::otaEnabled) {
            LOG_INFO("OTA", "OTA disabled by configuration");
            return false;
        }

        // Mark this connection as attempted before validating the settings.
        // This prevents loop() from logging the same configuration error
        // repeatedly on every iteration.
        startAttemptedForConnection = true;

        if (ProjectConfig::otaPassword == nullptr ||
            strlen(ProjectConfig::otaPassword) == 0) {
            LOG_ERROR(
                "OTA",
                "OTA password is empty; service will remain disabled until Wi-Fi reconnects"
            );
            return false;
        }

        ArduinoOTA.setPort(ProjectConfig::otaPort);
        ArduinoOTA.setHostname(ProjectConfig::otaHostname);
        ArduinoOTA.setPassword(ProjectConfig::otaPassword);

        configureCallbacks();

        ArduinoOTA.begin();
        running = true;

        LOG_INFO(
            "OTA",
            "OTA service started: hostname=%s, port=%u",
            ProjectConfig::otaHostname,
            ProjectConfig::otaPort
        );

        return true;
    }

    void loop(bool wifiConnected) {

        if (!ProjectConfig::otaEnabled) {
            return;
        }

        if (!wifiConnected) {
            if (running) {
                stop();
            }

            // A new attempt is allowed after the next station connection.
            startAttemptedForConnection = false;
            return;
        }

        if (!running && !startAttemptedForConnection) {
            begin();
        }

        if (running) {
            ArduinoOTA.handle();
        }
    }

    void stop() {

        if (running) {
            ArduinoOTA.end();
            running = false;

            LOG_INFO("OTA", "OTA service stopped: Wi-Fi unavailable");
        }

        startAttemptedForConnection = false;
    }

    bool isRunning() {
        return running;
    }

} // namespace OTAManager
