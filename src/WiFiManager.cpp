#include "WiFiManager.h"

#include <WiFi.h>
#include <Preferences.h>
#include <cstring>

#include "Logger.h"
#include "ProjectConfig.h"

namespace {

// Namespace used to store Wi-Fi credentials in ESP32 non-volatile storage.
constexpr char PREFERENCES_NAMESPACE[] = "wifi-config";

// Preferences instance used to persistently store the Wi-Fi configuration.
Preferences preferences;

// Tracks the current operating state of the Wi-Fi manager.
WiFiManager::State currentState = WiFiManager::State::Disabled;

// Indicates whether the Preferences storage has been initialized.
bool preferencesReady = false;

// Indicates whether the configuration access point is currently running.
bool accessPointActive = false;

// Stores the timestamp at which the current connection attempt started.
// Used to detect connection timeouts without blocking the main loop.
uint32_t connectionStartedAt = 0;

// Cached Wi-Fi credentials loaded from persistent storage.
String savedSSID;
String savedPassword;

/**
 * @brief Loads the saved Wi-Fi credentials from Preferences storage.
 *
 * The SSID and password are read from non-volatile storage.
 * Empty strings are returned if no credentials have been stored yet.
 */
void loadCredentials() {

    savedSSID = preferences.getString("ssid", "");
    savedPassword = preferences.getString("pass", "");

}

/**
 * @brief Starts a connection attempt using the saved Wi-Fi credentials.
 *
 * If no SSID is available, the configuration access point is started
 * instead of attempting a station connection.
 *
 * The connection process is asynchronous. The actual connection status
 * is monitored later by WiFiManager::loop().
 *
 * @return true if the connection process was started successfully,
 *         otherwise false.
 */
bool startConnection() {

    // Check whether valid Wi-Fi credentials are available.
    if (savedSSID.isEmpty()) {
        LOG_WARNING("WIFI", "No saved Wi-Fi credentials available");

        // Without credentials, provide an access point for configuration.
        return WiFiManager::startAccessPoint();
    }

    // Configure the ESP32 to operate as a Wi-Fi station.
    WiFi.mode(WIFI_STA);

    // Allow the ESP32 Wi-Fi driver to reconnect automatically
    // if the connection is unexpectedly lost.
    WiFi.setAutoReconnect(true);

    LOG_INFO("WIFI", "Connecting to network: %s", savedSSID.c_str());

    // Start the asynchronous connection process.
    WiFi.begin(savedSSID.c_str(), savedPassword.c_str());

    // Remember when the connection attempt started.
    // The timeout is evaluated in WiFiManager::loop().
    connectionStartedAt = millis();

    // Update the manager state to indicate an ongoing connection attempt.
    currentState = WiFiManager::State::Connecting;

    // A station connection attempt replaces the configuration access point.
    accessPointActive = false;

    return true;
}

} // anonymous namespace

namespace WiFiManager {

/**
 * @brief Initializes the Wi-Fi manager.
 *
 * Initializes Preferences storage, loads previously saved credentials
 * and applies the configured Wi-Fi startup mode.
 *
 * Depending on the configured startup mode, Wi-Fi is either:
 * - disabled completely,
 * - kept disabled until explicitly enabled,
 * - or enabled immediately.
 *
 * @return true if initialization was successful, otherwise false.
 */
bool begin() {

    // Initialize Preferences only once.
    if (!preferencesReady) {

        if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
            LOG_ERROR("WIFI", "Could not initialize Preferences");

            currentState = State::Error;
            return false;
        }

        preferencesReady = true;
    }

    // Load the previously stored network credentials.
    loadCredentials();

    // Check whether Wi-Fi is configured to remain disabled at startup.
    if (ProjectConfig::wifiStartMode == WIFI_START_DISABLED) {

        WiFi.mode(WIFI_OFF);
        currentState = State::Disabled;

        LOG_INFO("WIFI", "Wi-Fi startup disabled");
        return true;
    }

    // In on-demand mode, Wi-Fi remains disabled until explicitly enabled.
    if (ProjectConfig::wifiStartMode == WIFI_START_ON_DEMAND) {

        WiFi.mode(WIFI_OFF);
        currentState = State::Disabled;

        LOG_INFO("WIFI", "Wi-Fi waiting for on-demand activation");
        return true;
    }

    // Default behavior: enable Wi-Fi and attempt to connect immediately.
    return enable();
}

/**
 * @brief Processes asynchronous Wi-Fi state changes.
 *
 * This function must be called regularly from the main application loop.
 * It checks whether an ongoing connection attempt has succeeded or
 * exceeded the configured connection timeout.
 *
 * It also detects an unexpected loss of an established connection.
 *
 * The function is intentionally non-blocking.
 */
void loop() {

    // Handle an ongoing station connection attempt.
    if (currentState == State::Connecting) {

        // Check whether the ESP32 has successfully connected to the network.
        if (WiFi.status() == WL_CONNECTED) {

            currentState = State::Connected;

            LOG_INFO("WIFI", "Successfully connected to Wi-Fi");
            LOG_INFO("WIFI", "SSID: %s", WiFi.SSID().c_str());
            LOG_INFO("WIFI", "IP address: %s",
                     WiFi.localIP().toString().c_str());
            LOG_INFO("WIFI", "Signal strength: %d dBm",
                     WiFi.RSSI());

            return;
        }

        // Check whether the connection attempt has exceeded its timeout.
        // Unsigned subtraction keeps this check safe across millis() rollover.
        if (millis() - connectionStartedAt >=
            CONFIG_WIFI_CONNECT_TIMEOUT_MS) {

            LOG_ERROR("WIFI", "Wi-Fi connection failed!");
            LOG_WARNING("WIFI", "Connection timeout");
            LOG_WARNING("WIFI", "Starting configuration access point");

            // Stop the unsuccessful station connection attempt.
            WiFi.disconnect();

            // Provide a configuration network so new credentials can be entered.
            startAccessPoint();

            return;
        }
    }

    // Detect whether an established Wi-Fi connection has been lost.
    if (currentState == State::Connected &&
        WiFi.status() != WL_CONNECTED) {

        LOG_ERROR("WIFI", "Wi-Fi connection lost!");

        // Update the state to indicate that the station is no longer connected.
        currentState = State::Disconnected;
    }
}

/**
 * @brief Enables Wi-Fi and starts a connection attempt.
 *
 * If the manager is already connected or currently connecting,
 * no additional connection attempt is started.
 *
 * The saved credentials are reloaded before starting a new attempt.
 *
 * @return true if Wi-Fi activation was initiated or already active,
 *         otherwise false.
 */
bool enable() {

    // Ensure that the Preferences storage has been initialized.
    if (!preferencesReady) {
        LOG_ERROR("WIFI", "Wi-Fi manager has not been initialized");
        return false;
    }

    // Avoid starting another connection attempt if one is already active.
    if (currentState == State::Connected ||
        currentState == State::Connecting) {
        return true;
    }

    // Reload credentials in case they have changed since initialization.
    loadCredentials();

    LOG_INFO("WIFI", "Enabling Wi-Fi");

    // Start connecting with the currently stored credentials.
    return startConnection();
}

/**
 * @brief Completely disables Wi-Fi.
 *
 * Stops the configuration access point, disconnects the station
 * connection and switches off the Wi-Fi radio.
 *
 * The stored credentials are not deleted.
 */
void disable() {

    LOG_INFO("WIFI", "Disabling Wi-Fi");

    // Stop the access point and disconnect all connected clients.
    WiFi.softAPdisconnect(true);

    // Disconnect the station interface without erasing stored credentials.
    WiFi.disconnect(true, false);

    // Switch off the Wi-Fi radio completely.
    WiFi.mode(WIFI_OFF);

    // Reset the internal state of the Wi-Fi manager.
    accessPointActive = false;
    currentState = State::Disabled;
}

/**
 * @brief Stores new Wi-Fi credentials and starts a connection attempt.
 *
 * The supplied SSID and password are validated before being written
 * to persistent storage.
 *
 * The new credentials replace the previously stored credentials.
 *
 * @param ssid     Network name to connect to.
 * @param password Password of the selected network.
 *
 * @return true if the credentials were accepted and the connection
 *         process was started, otherwise false.
 */
bool connect(const char* ssid, const char* password) {

    // Validate the initialization state and input pointers.
    if (!preferencesReady || ssid == nullptr || password == nullptr) {
        return false;
    }

    // Create a local copy of the SSID and remove leading/trailing whitespace.
    String newSSID = ssid;
    newSSID.trim();

    // An empty SSID is not a valid network configuration.
    if (newSSID.isEmpty()) {
        LOG_WARNING("WIFI", "SSID must not be empty");
        return false;
    }

    // Persist the new credentials in non-volatile storage.
    preferences.putString("ssid", newSSID);
    preferences.putString("pass", password);

    // Update the in-memory credential cache.
    savedSSID = newSSID;
    savedPassword = password;

    // Immediately attempt to connect using the new credentials.
    return startConnection();
}

/**
 * @brief Starts the Wi-Fi configuration access point.
 *
 * The access point allows a client device to connect directly to the
 * reTerminal and access the configuration web interface.
 *
 * Depending on the configured password, the access point is started
 * either as an open network or as a password-protected network.
 *
 * @return true if the access point was started successfully,
 *         otherwise false.
 */
bool startAccessPoint() {

    // Read the configured access point password.
    const char* apPassword = CONFIG_WIFI_AP_PASSWORD;

    // Configure the ESP32 to operate as a Wi-Fi access point.
    WiFi.mode(WIFI_AP);

    bool started = false;

    // An empty password explicitly enables an open access point.
    if (strlen(apPassword) == 0) {

        LOG_WARNING("WIFI", "Starting open configuration access point");

        started = WiFi.softAP(CONFIG_WIFI_AP_SSID);

    }
    // WPA2 access point passwords must contain at least eight characters.
    else if (strlen(apPassword) >= 8) {

        LOG_INFO("WIFI", "Starting password-protected access point");

        started = WiFi.softAP(CONFIG_WIFI_AP_SSID, apPassword);

    }
    // Reject passwords that are too short.
    else {

        LOG_ERROR("WIFI", "Access point password must contain at least 8 characters");

        currentState = State::Error;
        return false;
    }

    // Check whether the ESP32 successfully started the access point.
    if (!started) {

        LOG_ERROR("WIFI", "Could not start access point");

        currentState = State::Error;
        return false;
    }

    // Update the internal state after successful activation.
    accessPointActive = true;
    currentState = State::AccessPoint;

    LOG_INFO("WIFI", "Access point started: %s",
             CONFIG_WIFI_AP_SSID);

    LOG_INFO("WIFI", "Access point IP: %s",
             WiFi.softAPIP().toString().c_str());

    return true;
}

/**
 * @brief Stops the configuration access point.
 *
 * If the access point is not active, the function returns immediately.
 *
 * After stopping the access point, the manager updates its state
 * according to the current station connection status.
 */
void stopAccessPoint() {

    // Nothing to do if the access point is already inactive.
    if (!accessPointActive) {
        return;
    }

    // Stop the access point and disconnect all connected clients.
    WiFi.softAPdisconnect(true);

    accessPointActive = false;

    LOG_INFO("WIFI", "Access point stopped");

    // Restore the appropriate state based on the station connection.
    if (WiFi.status() == WL_CONNECTED) {
        currentState = State::Connected;
    } else {
        currentState = State::Disconnected;
    }
}

/**
 * @brief Scans for available Wi-Fi networks.
 *
 * Performs a synchronous scan and copies the discovered networks
 * into the supplied array.
 *
 * Empty SSIDs are ignored because hidden networks must be configured
 * manually.
 *
 * Duplicate SSIDs are removed from the result.
 *
 * The previous Wi-Fi operating mode is restored after the scan.
 *
 * @param networks    Destination array for discovered networks.
 * @param maxNetworks Maximum number of entries that may be stored.
 *
 * @return Number of networks successfully stored in the destination array.
 */
size_t scanNetworks(Network* networks, size_t maxNetworks) {

    // Validate the destination array and its capacity.
    if (networks == nullptr || maxNetworks == 0) {
        return 0;
    }

    // Remember the operating state before changing the Wi-Fi mode.
    const bool wasDisabled = currentState == State::Disabled;
    const bool wasAPActive = accessPointActive;

    LOG_INFO("WIFI", "Scanning for available networks");

    // A station interface is required to scan for nearby networks.
    if (wasDisabled) {
        WiFi.mode(WIFI_STA);
    }
    // Keep the access point available while scanning.
    else if (wasAPActive) {
        WiFi.mode(WIFI_AP_STA);
    }

    // Perform a synchronous scan.
    // The second argument enables the inclusion of hidden networks
    // in the raw scan result. Empty SSIDs are filtered out below.
    const int16_t found = WiFi.scanNetworks(false, true);

    size_t stored = 0;

    // A non-negative return value indicates a completed scan.
    if (found >= 0) {

        // Process discovered networks until the destination array is full.
        for (int16_t i = 0; i < found && stored < maxNetworks; ++i) {

            String networkSSID = WiFi.SSID(i);

            // Hidden networks must be configured manually.
            if (networkSSID.isEmpty()) {
                continue;
            }

            // Check whether this SSID has already been added.
            bool duplicate = false;

            for (size_t j = 0; j < stored; ++j) {
                if (networks[j].ssid == networkSSID) {
                    duplicate = true;
                    break;
                }
            }

            // Skip duplicate entries.
            if (duplicate) {
                continue;
            }

            // Store the discovered network information.
            networks[stored].ssid = networkSSID;
            networks[stored].rssi = WiFi.RSSI(i);

            // Mark the network as secured unless it uses open authentication.
            networks[stored].secure =
                WiFi.encryptionType(i) != WIFI_AUTH_OPEN;

            ++stored;
        }

    } else {

        LOG_WARNING("WIFI", "Network scan failed");
    }

    // Release the scan results from the Wi-Fi driver.
    WiFi.scanDelete();

    // Restore the operating mode that was active before scanning.
    if (wasDisabled) {
        WiFi.mode(WIFI_OFF);
    } else if (wasAPActive) {
        WiFi.mode(WIFI_AP);
    }

    LOG_INFO("WIFI", "Scan complete: %u network(s) stored",
             static_cast<unsigned int>(stored));

    return stored;
}

/**
 * @brief Checks whether Wi-Fi is currently enabled.
 *
 * @return false only when the manager state is Disabled.
 */
bool isEnabled() {
    return currentState != State::Disabled;
}

/**
 * @brief Checks whether the station interface is connected to a network.
 *
 * @return true if the ESP32 has an active station connection.
 */
bool isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

/**
 * @brief Checks whether the configuration access point is active.
 *
 * @return true if the access point is running.
 */
bool isAccessPointActive() {
    return accessPointActive;
}

/**
 * @brief Returns the current Wi-Fi manager state.
 *
 * @return Current state of the Wi-Fi manager.
 */
State getState() {
    return currentState;
}

/**
 * @brief Returns the SSID of the active network interface.
 *
 * The station SSID is returned when connected to an external network.
 * Otherwise, the configured access point SSID is returned if the
 * access point is active.
 *
 * @return Active SSID or an empty string if no interface is connected.
 */
String getSSID() {

    if (isConnected()) {
        return WiFi.SSID();
    }

    if (accessPointActive) {
        return String(CONFIG_WIFI_AP_SSID);
    }

    return "";
}

/**
 * @brief Returns the IP address of the active network interface.
 *
 * The station IP address takes priority when connected to an external
 * Wi-Fi network. Otherwise, the access point IP address is returned.
 *
 * @return IP address as a string, or an empty string if unavailable.
 */
String getIPAddress() {

    if (isConnected()) {
        return WiFi.localIP().toString();
    }

    if (accessPointActive) {
        return WiFi.softAPIP().toString();
    }

    return "";
}

} // namespace WiFiManager
