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

constexpr int kStride = (EPD_7IN3E_WIDTH + 1) / 2;

// Choose one ink per element from the original image, including dithered areas.
uint8_t ContrastInk(const uint8_t *image, int x, int y, int width, int height)
{
    int light = 0;
    for (int row = y; row < y + height; ++row) {
        for (int col = x; col < x + width; ++col) {
            const uint8_t pair = image[row * kStride + col / 2];
            const uint8_t pixel = (col & 1) ? pair & 15 : pair >> 4;
            if (pixel == EPD_7IN3E_WHITE || pixel == EPD_7IN3E_YELLOW) ++light;
        }
    }
    return light * 2 >= width * height ? EPD_7IN3E_BLACK : EPD_7IN3E_WHITE;
}

// Odd edges on the one-pixel halo must preserve the neighboring nibble.
void FillRect(uint8_t *image, int x, int y, int width, int height, uint8_t color)
{
    for (int row = y; row < y + height; ++row) {
        for (int col = x; col < x + width; ++col) {
            uint8_t &pair = image[row * kStride + col / 2];
            pair = (col & 1) ? (pair & 0xf0) | color : (pair & 0x0f) | (color << 4);
        }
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
    const int start = EPD_7IN3E_WIDTH - 46 - length * 12;
    const uint8_t ink = ContrastInk(image, start, 11, length * 12, 14);
    // Paint all outlines before any strokes so adjacent squares stay joined.
    for (int pad = 1; pad >= 0; --pad) {
        const uint8_t color = pad ? (ink == EPD_7IN3E_BLACK ? EPD_7IN3E_WHITE : EPD_7IN3E_BLACK) : ink;
        int x = start;
        for (int i = 0; i < length; ++i, x += 12) {
            const char c = label[i];
            const int index = c == '-' ? 10 : c == '%' ? 11 : c == '~' ? 12 : c - '0';
            for (int col = 0; col < 5; ++col) {
                for (int row = 0; row < 7; ++row) {
                    if (glyphs[index][col] & (1 << row)) {
                        FillRect(image, x + col * 2 - pad, 11 + row * 2 - pad,
                                 2 + 2 * pad, 2 + 2 * pad, color);
                    }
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
    const uint8_t ink = ContrastInk(image, x + 2, y + 2, 34, 16);
    const uint8_t halo = ink == EPD_7IN3E_BLACK ? EPD_7IN3E_WHITE : EPD_7IN3E_BLACK;
    // Draw only the battery rim and terminal, leaving the empty area transparent.
    for (int pad = 1; pad >= 0; --pad) {
        const uint8_t color = pad ? halo : ink;
        FillRect(image, x + 2 - pad, y + 2 - pad, 30 + 2 * pad, 2 + 2 * pad, color);
        FillRect(image, x + 2 - pad, y + 16 - pad, 30 + 2 * pad, 2 + 2 * pad, color);
        FillRect(image, x + 2 - pad, y + 4 - pad, 2 + 2 * pad, 12 + 2 * pad, color);
        FillRect(image, x + 30 - pad, y + 4 - pad, 2 + 2 * pad, 12 + 2 * pad, color);
        FillRect(image, x + 32 - pad, y + 7 - pad, 4 + 2 * pad, 6 + 2 * pad, color);
    }
    if (!overlay.low) DrawRange(image, overlay);
    const int midpoint = (overlay.lower + overlay.upper) / 2;
    const int width = overlay.low ? 6 : 2 * ((midpoint + 5) / 10);
    const uint8_t fill = midpoint < 30 ? EPD_7IN3E_RED :
                         midpoint < 70 ? EPD_7IN3E_YELLOW : EPD_7IN3E_GREEN;
    // Separate the fill from photos containing the same color.
    FillRect(image, x + 5, y + 5, width + 2, 10, EPD_7IN3E_BLACK);
    FillRect(image, x + 6, y + 6, width, 8, fill);
}
