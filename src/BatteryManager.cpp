/*
 * BatteryManager.cpp - onboard E1001 battery measurement
 *
 * The measurement circuit is enabled only while samples are being collected.
 * Voltage is calculated from the calibrated ADC pin voltage and the onboard
 * 1:2 voltage divider. State of charge is estimated using a voltage curve.
 */

#include "BatteryManager.h"

#include <Arduino.h>
#include <esp32-hal-adc.h>

#include "ProjectConfig.h"
#include "Logger.h"

namespace {

    struct CalibrationPoint {
        float voltage;
        float percent;
    };

    // Voltage-to-SoC calibration points from the existing E1001 ESPHome setup.
    // Keep sorted from highest to lowest voltage for interpolation.
    constexpr CalibrationPoint batteryCurve[] = {
        {4.15f, 100.0f},
        {3.96f,  90.0f},
        {3.91f,  80.0f},
        {3.85f,  70.0f},
        {3.80f,  60.0f},
        {3.75f,  50.0f},
        {3.68f,  40.0f},
        {3.58f,  30.0f},
        {3.49f,  20.0f},
        {3.41f,  10.0f},
        {3.30f,   5.0f},
        {3.27f,   0.0f}
    };

    constexpr size_t calibrationPointCount =
        sizeof(batteryCurve) / sizeof(batteryCurve[0]);

    bool initialized = false;
    bool available = false;
    uint32_t lastMeasurement = 0;
    uint32_t rawAverage = 0;
    uint32_t adcMillivolts = 0;
    float batteryVoltage = 0.0f;
    uint8_t stateOfCharge = 0;

    float calculateStateOfCharge(float voltage) {

        if (voltage >= batteryCurve[0].voltage) {
            return 100.0f;
        }

        if (voltage <= batteryCurve[calibrationPointCount - 1].voltage) {
            return 0.0f;
        }

        for (size_t i = 0; i < calibrationPointCount - 1; ++i) {
            const CalibrationPoint& upper = batteryCurve[i];
            const CalibrationPoint& lower = batteryCurve[i + 1];

            if (voltage <= upper.voltage && voltage >= lower.voltage) {
                const float ratio =
                    (voltage - lower.voltage) /
                    (upper.voltage - lower.voltage);

                return lower.percent +
                    ratio * (upper.percent - lower.percent);
            }
        }

        return 0.0f;
    }

    void measureBattery() {

        // Power the divider only for the duration of the measurement.
        digitalWrite(ProjectConfig::batteryEnablePin, HIGH);
        delay(ProjectConfig::batterySettleTimeMs);

        // Arduino-ESP32 3.x requires the pin to be registered as an ADC
        // channel before analogSetPinAttenuation() can configure it.
        // The first read performs that ADC channel initialization.
        (void)analogRead(ProjectConfig::batteryAdcPin);
        analogSetPinAttenuation(
            ProjectConfig::batteryAdcPin,
            ADC_11db
        );

        uint64_t rawTotal = 0;
        uint64_t millivoltTotal = 0;

        for (uint8_t i = 0; i < ProjectConfig::batterySampleCount; ++i) {
            rawTotal += analogRead(ProjectConfig::batteryAdcPin);
            millivoltTotal += analogReadMilliVolts(
                ProjectConfig::batteryAdcPin
            );
            delay(ProjectConfig::batterySampleIntervalMs);
        }

        // Always turn the measurement circuit off after sampling.
        digitalWrite(ProjectConfig::batteryEnablePin, LOW);

        rawAverage = static_cast<uint32_t>(
            rawTotal / ProjectConfig::batterySampleCount
        );

        adcMillivolts = static_cast<uint32_t>(
            millivoltTotal / ProjectConfig::batterySampleCount
        );

        batteryVoltage =
            (adcMillivolts / 1000.0f) *
            ProjectConfig::batteryDividerMultiplier;

        const float estimatedPercent = calculateStateOfCharge(batteryVoltage);
        stateOfCharge = static_cast<uint8_t>(estimatedPercent + 0.5f);
        available = true;

        LOG_DEBUG(
            "BATTERY",
            "ADC raw=%lu, ADC=%lu mV, battery=%.3f V, SoC=%u%%",
            static_cast<unsigned long>(rawAverage),
            static_cast<unsigned long>(adcMillivolts),
            batteryVoltage,
            stateOfCharge
        );
    }

} // anonymous namespace

namespace BatteryManager {

    bool begin() {

        if (initialized) {
            return true;
        }

        pinMode(ProjectConfig::batteryEnablePin, OUTPUT);
        digitalWrite(ProjectConfig::batteryEnablePin, LOW);

        // Do not call pinMode() on the ADC input. On Arduino-ESP32 this can
        // register the pin as a digital GPIO bus and prevent ADC ownership.
        analogReadResolution(12);

        // ADC attenuation is configured during the first powered measurement,
        // after analogRead() has registered the pin with the ADC driver.
        initialized = true;
        lastMeasurement = millis() - ProjectConfig::batteryUpdateIntervalMs;

        LOG_INFO(
            "BATTERY",
            "Battery monitor initialized (enable GPIO%u, ADC GPIO%u)",
            ProjectConfig::batteryEnablePin,
            ProjectConfig::batteryAdcPin
        );

        return true;
    }

    void loop() {

        if (!initialized) {
            return;
        }

        const uint32_t now = millis();

        if (now - lastMeasurement < ProjectConfig::batteryUpdateIntervalMs) {
            return;
        }

        lastMeasurement = now;
        measureBattery();
    }

    float getVoltage() {
        return batteryVoltage;
    }

    uint8_t getStateOfCharge() {
        return stateOfCharge;
    }

    uint32_t getAdcMillivolts() {
        return adcMillivolts;
    }

    uint32_t getRawAverage() {
        return rawAverage;
    }

    bool isAvailable() {
        return available;
    }

    bool isInitialized() {
        return initialized;
    }

} // namespace BatteryManager
