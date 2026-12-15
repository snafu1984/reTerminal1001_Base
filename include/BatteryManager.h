#pragma once

#include <Arduino.h>

/**
 * @brief Measures the onboard E1001 battery voltage and estimates its charge.
 *
 * The state-of-charge value is an estimate based on the configured voltage
 * calibration curve. It is not a coulomb-counted capacity measurement.
 */
namespace BatteryManager {

    /** Initialize the battery measurement circuit and ADC. */
    bool begin();

    /** Perform a measurement when the configured update interval has elapsed. */
    void loop();

    /** Return the most recently measured battery voltage in volts. */
    float getVoltage();

    /** Return the estimated state of charge in percent (0-100). */
    uint8_t getStateOfCharge();

    /** Return the most recently measured ADC pin voltage in millivolts. */
    uint32_t getAdcMillivolts();

    /** Return the most recently measured average raw ADC value. */
    uint32_t getRawAverage();

    /** Return true after at least one valid measurement has completed. */
    bool isAvailable();

    /** Return whether the manager has been initialized. */
    bool isInitialized();

    /** Ensure the battery measurement circuit is powered down before sleep. */
    void prepareForSleep();

} // namespace BatteryManager
