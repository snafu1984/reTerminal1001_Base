#pragma once

namespace SystemManager {

    /**
     * @brief Initializes the system and all registered modules.
     */
    void begin();

    /**
     * @brief Executes the periodic update cycle.
     */
    void loop();

    /**
     * @brief Returns whether the system has been initialized.
     */
    bool isInitialized();

} // namespace SystemManager
