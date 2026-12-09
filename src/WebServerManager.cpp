
#include "WebServerManager.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

#include "Logger.h"
#include "WiFiManager.h"
#include "WebPages.h"

namespace {

    constexpr uint16_t HTTP_PORT = 80;
    constexpr uint8_t DNS_PORT = 53;
    constexpr size_t MAX_SCAN_NETWORKS = 20;

    WebServer server(HTTP_PORT);
    DNSServer dnsServer;

    bool initialized = false;
    bool httpActive = false;
    bool dnsActive = false;

    bool connectionPending = false;
    String pendingSSID;
    String pendingPassword;

    String jsonEscape(const String& input) {

        String output;

        for (size_t i = 0; i < input.length(); ++i) {

            const char c = input[i];

            switch (c) {

                case '"':
                    output += "\\\"";
                    break;

                case '\\':
                    output += "\\\\";
                    break;

                case '\n':
                    output += "\\n";
                    break;

                case '\r':
                    output += "\\r";
                    break;

                case '\t':
                    output += "\\t";
                    break;

                default:
                    if (static_cast<uint8_t>(c) >= 0x20) {
                        output += c;
                    }
                    break;
            }
        }

        return output;
    }

    void handleRoot() {

        server.send_P(
            200,
            "text/html; charset=utf-8",
            WebPages::SETUP_HTML
        );
    }

    void handleStatus() {

        const bool connected = WiFiManager::isConnected();
        const bool apActive = WiFiManager::isAccessPointActive();

        String ssid = WiFiManager::getSSID();
        String ip = WiFiManager::getIPAddress();

        String json = "{";

        json += "\"connected\":";
        json += connected ? "true" : "false";

        json += ",\"ap\":";
        json += apActive ? "true" : "false";

        json += ",\"ssid\":\"";
        json += jsonEscape(ssid);
        json += "\"";

        json += ",\"ip\":\"";
        json += jsonEscape(ip);
        json += "\"";

        json += "}";

        server.send(
            200,
            "application/json",
            json
        );
    }

    void handleWiFiScan() {

        WiFiManager::Network networks[MAX_SCAN_NETWORKS];

        LOG_INFO("WEB", "Starting Wi-Fi network scan");

        const size_t count = WiFiManager::scanNetworks(
            networks,
            MAX_SCAN_NETWORKS
        );

        String json = "[";

        for (size_t i = 0; i < count; ++i) {

            if (i > 0) {
                json += ",";
            }

            json += "{";

            json += "\"ssid\":\"";
            json += jsonEscape(networks[i].ssid);
            json += "\"";

            json += ",\"rssi\":";
            json += String(networks[i].rssi);

            json += ",\"secure\":";
            json += networks[i].secure ? "true" : "false";

            json += "}";
        }

        json += "]";

        server.send(
            200,
            "application/json",
            json
        );

        LOG_INFO(
            "WEB",
            "Wi-Fi scan completed: %u network(s)",
            static_cast<unsigned int>(count)
        );
    }

    void handleSetupSave() {

        String ssid = server.arg("ssid");
        String password = server.arg("pass");

        ssid.trim();

        if (ssid.isEmpty()) {

            server.send(
                400,
                "text/plain",
                "SSID must not be empty"
            );

            return;
        }

        pendingSSID = ssid;
        pendingPassword = password;
        connectionPending = true;

        LOG_INFO("WEB", "Wi-Fi credentials received");

        server.send(
            200,
            "text/plain",
            "Wi-Fi settings saved. Connecting..."
        );
    }

    void handleNotFound() {

        if (WiFiManager::isAccessPointActive()) {

            server.sendHeader(
                "Location",
                String("http://") +
                    WiFiManager::getIPAddress() +
                    "/setup",
                true
            );

            server.send(302, "text/plain", "");

            return;
        }

        server.send(
            404,
            "text/plain",
            "Not found"
        );
    }

    void setupRoutes() {

        server.on("/", HTTP_GET, handleRoot);
        server.on("/setup", HTTP_GET, handleRoot);

        server.on("/api/status", HTTP_GET, handleStatus);
        server.on("/api/wifi/scan", HTTP_GET, handleWiFiScan);

        server.on("/setup/save", HTTP_POST, handleSetupSave);

        // Captive portal detection endpoints.
        server.on("/generate_204", HTTP_GET, handleRoot);
        server.on("/hotspot-detect.html", HTTP_GET, handleRoot);
        server.on("/connecttest.txt", HTTP_GET, handleRoot);
        server.on("/ncsi.txt", HTTP_GET, handleRoot);

        server.onNotFound(handleNotFound);
    }

    bool isNetworkAvailable() {

        return WiFiManager::isConnected() ||
               WiFiManager::isAccessPointActive();
    }

    void updateHttpServer() {

        const bool networkAvailable = isNetworkAvailable();

        if (networkAvailable && !httpActive) {

            server.begin();
            httpActive = true;

            LOG_INFO(
                "WEB",
                "HTTP server started on port %u",
                HTTP_PORT
            );
        }

        if (!networkAvailable && httpActive) {

            server.stop();
            httpActive = false;

            LOG_INFO(
                "WEB",
                "HTTP server stopped: no active network interface"
            );
        }
    }

    void updateCaptivePortal() {

        const bool apActive = WiFiManager::isAccessPointActive();

        if (apActive && !dnsActive) {

            const IPAddress apIP = WiFi.softAPIP();

            dnsActive = dnsServer.start(
                DNS_PORT,
                "*",
                apIP
            );

            if (dnsActive) {
                LOG_INFO(
                    "WEB",
                    "Captive portal DNS started at %s",
                    apIP.toString().c_str()
                );
            } else {
                LOG_ERROR("WEB", "Could not start captive portal DNS");
            }
        }

        if (!apActive && dnsActive) {

            dnsServer.stop();
            dnsActive = false;

            LOG_INFO("WEB", "Captive portal DNS stopped");
        }
    }

}

namespace WebServerManager {

    bool begin() {

        if (initialized) {
            return true;
        }

        setupRoutes();

        initialized = true;

        LOG_INFO("WEB", "Web server manager initialized");

        // Start HTTP/DNS only when a network interface is available.
        updateHttpServer();
        updateCaptivePortal();

        return true;
    }

    void loop() {

        if (!initialized) {
            return;
        }

        // React to Wi-Fi activation and deactivation.
        updateHttpServer();
        updateCaptivePortal();

        if (httpActive) {
            server.handleClient();
        }

        if (dnsActive) {
            dnsServer.processNextRequest();
        }

        if (connectionPending) {

            connectionPending = false;

            LOG_INFO(
                "WEB",
                "Starting connection to configured network"
            );

            if (!WiFiManager::connect(
                    pendingSSID.c_str(),
                    pendingPassword.c_str())) {

                LOG_ERROR(
                    "WEB",
                    "Could not start Wi-Fi connection"
                );
            }

            pendingSSID = "";
            pendingPassword = "";
        }
    }

    void stop() {

        if (!initialized) {
            return;
        }

        if (dnsActive) {
            dnsServer.stop();
            dnsActive = false;
        }

        if (httpActive) {
            server.stop();
            httpActive = false;
        }

        initialized = false;

        LOG_INFO("WEB", "Web server manager stopped");
    }

    bool isRunning() {
        return initialized;
    }

}
