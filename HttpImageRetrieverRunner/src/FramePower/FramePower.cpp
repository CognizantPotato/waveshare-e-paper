#include "FramePower.h"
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
    return {interval, battery_low};
#else
    return {kBatteryIntervalMs, false};
#endif
}

void DrawLowBatteryIcon(uint8_t *image)
{
    constexpr int x = EPD_7IN3E_WIDTH - 46;
    constexpr int y = 8;
    FillRect(image, x, y, 38, 20, EPD_7IN3E_WHITE);
    FillRect(image, x + 2, y + 2, 30, 16, EPD_7IN3E_BLACK);
    FillRect(image, x + 32, y + 7, 4, 6, EPD_7IN3E_BLACK);
    FillRect(image, x + 4, y + 4, 26, 12, EPD_7IN3E_WHITE);
    FillRect(image, x + 6, y + 6, 6, 8, EPD_7IN3E_RED);
}
