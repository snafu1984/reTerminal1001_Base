
#pragma once

namespace WebServerManager {

    /**
     * @brief Initializes the HTTP server and captive portal.
     */
    bool begin();

    /**
     * @brief Handles HTTP requests and captive portal DNS requests.
     */
    void loop();

    /**
     * @brief Stops the HTTP server and DNS service.
     */
    void stop();

    bool isRunning();

}

