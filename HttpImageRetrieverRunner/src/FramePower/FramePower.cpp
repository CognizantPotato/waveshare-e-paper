#include "FramePower.h"
#include "ChargeEstimate.h"
#include "../e-Paper/EPD_7in3e.h"

namespace {
constexpr uint32_t kBatteryIntervalMs = 600000;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
// Olimex ESP32-S3-DevKit-LiPo Rev B
constexpr uint8_t kExternalSensePin = 5;
constexpr uint8_t kBatterySensePin = 6;
constexpr uint32_t kExternalIntervalMs = 30000;
constexpr uint32_t kWarnMv = 3550;
constexpr uint32_t kRecoverMv = 3700;
RTC_DATA_ATTR bool battery_low = false;
RTC_DATA_ATTR ChargeEstimate estimate = {};

uint32_t SampleMillivolts(uint8_t pin)
{
    analogReadMilliVolts(pin); // Discard the first conversion after switching channels.
    uint32_t total = 0;
    for (int i = 0; i < 8; ++i) {
        total += analogReadMilliVolts(pin);
        delay(1);
    }
    return total / 8;
}
#endif

// Every rectangle begins and ends on a packed byte boundary (two pixels).
void FillRect(uint8_t *image, int x, int y, int width, int height, uint8_t color)
{
    const size_t stride = (EPD_7IN3E_WIDTH + 1) / 2;
    const uint8_t pair = (color << 4) | color;
    for (int row = y; row < y + height; ++row) {
        memset(image + row * stride + x / 2, pair, width / 2);
    }
}
}

FramePower ReadFramePower()
{
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    const bool external = SampleMillivolts(kExternalSensePin) > 400;
    const uint32_t battery_mv = SampleMillivolts(kBatterySensePin) * (470 + 150) / 150;
    battery_low = !external && battery_mv <= (battery_low ? kRecoverMv : kWarnMv);
    const uint32_t interval = external ? kExternalIntervalMs : kBatteryIntervalMs;
    Serial.printf("Power: %s, battery sense: %lu mV, low warning: %s, poll: %lu s\n",
                  external ? "external" : "battery", (unsigned long)battery_mv,
                  battery_low ? "on" : "off", (unsigned long)(interval / 1000));
    const BatteryOverlay overlay = estimate.Update(external, battery_mv, time(nullptr));
    if (!external) {
        return {interval, {battery_low, 0, 0}};
    }
    if (overlay.upper) {
        Serial.printf("Estimated battery: ~%d-%d%%\n", overlay.lower, overlay.upper);
    } else {
        Serial.println("Battery estimate unavailable.");
    }
    return {interval, overlay};
#else
    return {kBatteryIntervalMs, {}};
#endif
}

namespace {
// Five columns per glyph. Each set bit paints a 2x2 square.
void DrawRange(uint8_t *image, BatteryOverlay overlay)
{
    static constexpr uint8_t glyphs[][5] = {
        {62, 81, 73, 69, 62}, {0, 66, 127, 64, 0}, {66, 97, 81, 73, 70},
        {33, 65, 69, 75, 49}, {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57},
        {60, 74, 73, 73, 48}, {1, 113, 9, 5, 3}, {54, 73, 73, 73, 54},
        {6, 73, 73, 41, 30}, {8, 8, 8, 8, 8}, {35, 19, 8, 100, 98},
        {8, 4, 8, 16, 8} // dash, percent, tilde
    };
    char label[10];
    const int length = snprintf(label, sizeof(label), "~%d-%d%%", overlay.lower, overlay.upper);
    if (length <= 0 || length >= (int)sizeof(label)) return;
    int x = EPD_7IN3E_WIDTH - 46 - length * 12;
    FillRect(image, x - 4, 8, length * 12 + 4, 20, EPD_7IN3E_WHITE);
    for (int i = 0; i < length; ++i, x += 12) {
        const char c = label[i];
        const int index = c == '-' ? 10 : c == '%' ? 11 : c == '~' ? 12 : c - '0';
        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                if (glyphs[index][col] & (1 << row)) {
                    FillRect(image, x + col * 2, 11 + row * 2, 2, 2, EPD_7IN3E_BLACK);
                }
            }
        }
    }
}
}

void DrawBatteryOverlay(uint8_t *image, BatteryOverlay overlay)
{
    if (!overlay.low && !overlay.upper) return;
    constexpr int x = EPD_7IN3E_WIDTH - 46;
    constexpr int y = 8;
    FillRect(image, x, y, 38, 20, EPD_7IN3E_WHITE);
    FillRect(image, x + 2, y + 2, 30, 16, EPD_7IN3E_BLACK);
    FillRect(image, x + 32, y + 7, 4, 6, EPD_7IN3E_BLACK);
    FillRect(image, x + 4, y + 4, 26, 12, EPD_7IN3E_WHITE);
    if (overlay.low) {
        FillRect(image, x + 6, y + 6, 6, 8, EPD_7IN3E_RED);
    } else {
        DrawRange(image, overlay);
        const int width = 2 * ((overlay.lower + overlay.upper + 10) / 20);
        const int midpoint = (overlay.lower + overlay.upper) / 2;
        const uint8_t color = midpoint < 30 ? EPD_7IN3E_RED :
                              midpoint < 70 ? EPD_7IN3E_YELLOW : EPD_7IN3E_GREEN;
        FillRect(image, x + 6, y + 6, width, 8, color);
    }
}
