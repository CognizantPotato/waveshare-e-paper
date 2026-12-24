#pragma once

#include <stdint.h>

struct BatteryOverlay {
    bool low;
    uint8_t lower;
    uint8_t upper; // Zero when no external-power estimate is available.

    bool operator!=(const BatteryOverlay &other) const
    {
        return low != other.low || lower != other.lower || upper != other.upper;
    }
};

struct FramePower {
    uint32_t interval_ms;
    BatteryOverlay overlay;
};

FramePower ReadFramePower();
void DrawBatteryOverlay(uint8_t *image, BatteryOverlay overlay);
