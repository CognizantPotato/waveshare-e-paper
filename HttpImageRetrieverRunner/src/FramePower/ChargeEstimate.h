#pragma once

#include "FramePower.h"
#include <time.h>

// Plain data retained across timer wakes. A cold boot needs only voltage.
struct ChargeEstimate {
    time_t last_sample;
    float percent;
    uint8_t center;
    bool plugged_in;
    bool initialized;

    // Generic 4.2 V Li-ion approximation under light charge, not a
    // measured Adafruit discharge curve. Interpolate between points.
    static float FromVoltage(uint32_t mv)
    {
        static constexpr uint16_t volts[] = {
            3300, 3650, 3730, 3780, 3820, 3860, 3910, 3970, 4050, 4130, 4200
        };
        if (mv <= volts[0]) return 0;
        for (unsigned i = 1; i < sizeof(volts) / sizeof(volts[0]); ++i) {
            if (mv <= volts[i]) {
                return 10.0f * (i - 1 + float(mv - volts[i-1]) / (volts[i] - volts[i-1]));
            }
        }
        return 100;
    }

    BatteryOverlay Update(bool external, uint32_t mv, time_t now)
    {
        if (mv < 2800 || mv > 4300) {
            *this = {};
            return {};
        }

        const float voltage = FromVoltage(mv);
        const double elapsed = difftime(now, last_sample);
        // Allow for the 10-minute battery poll. Never credit an unknown
        // interval, including the wake on which USB is first detected.
        const bool recent = initialized && elapsed >= 0 && elapsed <= (plugged_in ? 180 : 900);
        last_sample = now;
        initialized = true;
        if (!external) {
            percent = voltage;
            plugged_in = false;
            center = 0;
            return {};
        }

        if (!recent) {
            percent = voltage;
            center = 0;
        } else if (!plugged_in) {
            percent = (percent + voltage) / 2;
        } else {
            constexpr float capacityMah = 4400; // Adafruit 354
            constexpr float currentMa = 100;    // Olimex Rev B nominal
            // Stop counting time near constant-voltage taper. Slowly
            // correct toward live readings, independent of poll frequency.
            if (mv < 4140 && mv >= 3300) {
                percent += elapsed * currentMa * 100 / (3600 * capacityMah);
            }
            percent += (voltage - percent) * (elapsed / 7200.0);
        }
        plugged_in = true;
        // External power alone cannot prove current is flowing. Limit
        // the influence of elapsed time and stale pre-plug readings.
        if (percent > voltage + 5) percent = voltage + 5;
        if (percent < voltage - 5) percent = voltage - 5;

        // Five-point steps with one extra point of hysteresis each way.
        if (!center || percent >= center + 3.5f || percent <= center - 3.5f) {
            center = static_cast<uint8_t>((percent + 2.5f) / 5) * 5;
            if (center < 5) center = 5;
            if (center > 95) center = 95;
        }
        if (center >= 90) return {false, 80, 100};
        return {false, static_cast<uint8_t>(center - 5), static_cast<uint8_t>(center + 5)};
    }
};
