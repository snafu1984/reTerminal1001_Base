#include "WebServerManager.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

#include "Logger.h"
#include "WiFiManager.h"
#include "WebPages.h"

namespace {

    // -------------------------------------------------------------------------
    // Configuration
    // -------------------------------------------------------------------------

    constexpr uint16_t HTTP_PORT = 80;
    constexpr uint8_t DNS_PORT = 53;
    constexpr size_t MAX_SCAN_NETWORKS = 20;

    // HTTP server instance.
    WebServer server(HTTP_PORT);

    // DNS server used for captive portal requests.
    DNSServer dnsServer;

    // Indicates whether the HTTP server has been initialized.
    bool initialized = false;

    // Indicates whether the captive portal DNS service is running.
    bool dnsActive = false;

    // Pending Wi-Fi configuration received through the web interface.
    bool connectionPending = false;
    String pendingSSID;
    String pendingPassword;


    // -------------------------------------------------------------------------
    // Utility functions
    // -------------------------------------------------------------------------

    /**
     * @brief Escapes special characters for JSON output.
     *
     * @param input Input string.
     * @return JSON-safe string.
     */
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


    // -------------------------------------------------------------------------
    // HTTP request handlers
    // -------------------------------------------------------------------------

    /**
     * @brief Serves the main setup page.
     */
    void handleRoot() {

        server.send_P(
            200,
            "text/html; charset=utf-8",
            WebPages::SETUP_HTML
        );
    }

    /**
     * @brief Returns the current Wi-Fi connection status as JSON.
     */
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

    /**
     * @brief Scans for available Wi-Fi networks.
     *
     * The results are returned as a JSON array containing:
     * - SSID
     * - RSSI
     * - Security status
     */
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

    /**
     * @brief Receives new Wi-Fi credentials from the setup page.
     *
     * The credentials are temporarily stored until the main loop
     * processes the connection request.
     */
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

    /**
     * @brief Handles unknown HTTP requests.
     *
     * When the configuration access point is active,
     * unknown requests are redirected to the setup page.
     */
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


    // -------------------------------------------------------------------------
    // HTTP route configuration
    // -------------------------------------------------------------------------

    /**
     * @brief Registers all HTTP routes.
     */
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


    // -------------------------------------------------------------------------
    // Captive portal DNS management
    // -------------------------------------------------------------------------

    /**
     * @brief Starts or stops the captive portal DNS service.
     *
     * DNS redirection is only active while the configuration
     * access point is running.
     */
    void updateCaptivePortal() {

        const bool apActive = WiFiManager::isAccessPointActive();

        // Start DNS redirection when the access point becomes active.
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

        // Stop DNS redirection when the access point is no longer active.
        if (!apActive && dnsActive) {

            dnsServer.stop();
            dnsActive = false;

            LOG_INFO("WEB", "Captive portal DNS stopped");
        }
    }

} // anonymous namespace


// =============================================================================
// WebServerManager namespace
// =============================================================================

namespace WebServerManager {

    /**
     * @brief Initializes the HTTP server and captive portal.
     *
     * @return true if initialization was successful.
     */
    bool begin() {

        if (initialized) {
            return true;
        }

        setupRoutes();

        server.begin();

        initialized = true;

        LOG_INFO(
            "WEB",
            "HTTP server started on port %u",
            HTTP_PORT
        );

        updateCaptivePortal();

        return true;
    }

    /**
     * @brief Handles incoming HTTP and DNS requests.
     *
     * Also processes pending Wi-Fi configuration requests.
     */
    void loop() {

        if (!initialized) {
            return;
        }

        // Handle incoming HTTP requests.
        server.handleClient();

        // Keep captive portal DNS state synchronized.
        updateCaptivePortal();

        // Process DNS requests while the captive portal is active.
        if (dnsActive) {
            dnsServer.processNextRequest();
        }

        // Process pending Wi-Fi connection requests.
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

    /**
     * @brief Stops the HTTP server and DNS service.
     */
    void stop() {

        if (!initialized) {
            return;
        }

        // Stop captive portal DNS if active.
        if (dnsActive) {

            dnsServer.stop();
            dnsActive = false;
        }

        // Stop the HTTP server.
        server.stop();

        initialized = false;

        LOG_INFO("WEB", "Web server stopped");
    }

    /**
     * @brief Checks whether the HTTP server is running.
     *
     * @return true if the server is initialized.
     */
    bool isRunning() {

        return initialized;
    }

} // namespace WebServerManager