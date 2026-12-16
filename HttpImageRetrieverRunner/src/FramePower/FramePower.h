#pragma once

#include <stdint.h>

struct FramePower {
    uint32_t interval_ms;
    bool show_low_battery;
};

FramePower ReadFramePower();
void DrawLowBatteryIcon(uint8_t *image);
