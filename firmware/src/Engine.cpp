#include "Engine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// CHANGED: moon level relative to the hands (0.0-1.0), lower = dimmer moon
const float MOON_LEVEL = 0.5f;

// CHANGED: draws a hand centred on one LED, halfWidth LEDs to each side
static void drawHand(RGBColor* ledBuffer, int ledCount, int centre, int halfWidth, RGBColor col) {
    for (int i = -halfWidth; i <= halfWidth; i++) {
        ledBuffer[(centre + i + ledCount) % ledCount] = col;
    }
}

RGBColor hexToRgb(const char* hexStr) {
    RGBColor color = {0, 0, 0};
    if (!hexStr || hexStr[0] != '#') return color;
    long number = strtol(&hexStr[1], NULL, 16);
    color.r = (uint8_t)((number >> 16) & 0xFF);
    color.g = (uint8_t)((number >> 8) & 0xFF);
    color.b = (uint8_t)(number & 0xFF);
    return color;
}

void mapTimeToLEDIndices(int hour, int minute, int ledCount, int &hourLED, int &minuteLED) {
    float h6 = ((hour - 6 + 12) % 12) + minute / 60.0;
    hourLED = (int)round((h6 / 12.0) * ledCount) % ledCount;
    minuteLED = (int)round((minute / 60.0 * ledCount) + (ledCount / 2)) % ledCount;
    if (hourLED < 0) hourLED = 0;
    if (hourLED >= ledCount) hourLED = ledCount - 1;
    if (minuteLED < 0) minuteLED = 0;
    if (minuteLED >= ledCount) minuteLED = ledCount - 1;
}

float calculateCurrentBrightness(int hour, int minute, ConfigSettings config) {
    if (config.timerScheduleEnabled) {
        int off = config.timerOffHour;
        int on = config.timerOnHour;
        bool isOff = (off < on) ? (hour >= off && hour < on) : (hour >= off || hour < on);
        if (isOff) return 0.0f;
    }
    if (hour >= 6 && hour < 18) return config.brightnessDay;
    return config.brightnessNight;
}

void generateLEDStripBuffer(int hour, int minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config) {
    for (int i = 0; i < ledCount; i++) {
        ledBuffer[i].r = 0;
        ledBuffer[i].g = 0;
        ledBuffer[i].b = 0;
    }

    float illumRatio = 1.0f - fabsf(1.0f - (2.0f * moonPhase));
    int activeArcCount = (int)round(illumRatio * ledCount);

    if (activeArcCount > 0) {
        float targetAngle = config.moonArcAngleOffset;
        int centerIndex = (int)(((targetAngle + 180.0) / 360.0) * ledCount) % ledCount;
        int halfSpan = activeArcCount / 2;

        const int fadeWidth = 35;  // CHANGED: longer fade (was 20), in LEDs at each end
        for (int i = -halfSpan; i <= halfSpan; i++) {
            int idx = (centerIndex + i + ledCount) % ledCount;
            if (idx < 0) idx = 0;
            if (idx >= ledCount) idx = ledCount - 1;
            float intensity = 1.0f;
            if (activeArcCount < ledCount && halfSpan - abs(i) < fadeWidth) {
                intensity = (halfSpan - abs(i)) / (float)fadeWidth;
                intensity *= intensity;  // CHANGED: curved so the fade looks gradual to the eye
            }
            intensity *= MOON_LEVEL;  // CHANGED: dim the moon so the hands stand out
            RGBColor moonCol = hexToRgb(config.colorMoon);
            ledBuffer[idx].r = (uint8_t)(moonCol.r * intensity);
            ledBuffer[idx].g = (uint8_t)(moonCol.g * intensity);
            ledBuffer[idx].b = (uint8_t)(moonCol.b * intensity);
        }
    }

    if (config.clockEnabled) {
        int ih, im;
        mapTimeToLEDIndices(hour, minute, ledCount, ih, im);
        RGBColor hRgb = hexToRgb(config.colorHour);
        RGBColor mRgb = hexToRgb(config.colorMinute);

        // CHANGED: both hands are 3 LEDs wide. If they share a position, the
        // hour hand widens to 5 so it still shows either side of the minute hand
        drawHand(ledBuffer, ledCount, ih, (ih == im) ? 2 : 1, hRgb);
        drawHand(ledBuffer, ledCount, im, 1, mRgb);
    }
}