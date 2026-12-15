#include "Engine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

RGBColor hexToRgb(const char* hexStr) {
    RGBColor color = {0, 0, 0};
    if (!hexStr || hexStr[0] != '#') return color;
    long number = strtol(&hexStr[1], NULL, 16);
    color.r = (number >> 16) & 0xFF;
    color.g = (number >> 8) & 0xFF;
    color.b = number & 0xFF;
    return color;
}

void mapTimeToLEDIndices(int hour, int minute, int ledCount, int &hourLED, int &minuteLED) {
    float hourFraction = ((hour - 6 + 12) % 12) + (minute / 60.0);
    hourLED = (int)round((hourFraction / 12.0) * ledCount) % ledCount;
    minuteLED = (int)round(((minute / 60.0) * ledCount) + (ledCount / 2)) % ledCount;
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
    return config.brightnessDay;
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
        int centerIndex = (int)round(((fmodf(targetAngle + 180.0f, 360.0f)) / 360.0f) * ledCount) % ledCount;
        int halfSpan = activeArcCount / 2;
        RGBColor moonRgb = hexToRgb(config.colorMoonArc);

        for (int i = -halfSpan; i <= halfSpan; i++) {
            int idx = (centerIndex + i + ledCount) % ledCount;
            if (idx < 0) idx = 0;
            if (idx >= ledCount) idx = ledCount - 1;
            ledBuffer[idx].r = moonRgb.r;
            ledBuffer[idx].g = moonRgb.g;
            ledBuffer[idx].b = moonRgb.b;
        }
    }

    if (config.clockEnabled) {
        int ih, im;
        mapTimeToLEDIndices(hour, minute, ledCount, ih, im);
        RGBColor hRgb = hexToRgb(config.colorHour);
        RGBColor mRgb = hexToRgb(config.colorMinute);

        if (ih != im) {
            ledBuffer[ih].r = hRgb.r; ledBuffer[ih].g = hRgb.g; ledBuffer[ih].b = hRgb.b;
            ledBuffer[im].r = mRgb.r; ledBuffer[im].g = mRgb.g; ledBuffer[im].b = mRgb.b;
        } else {
            ledBuffer[im].r = mRgb.r; ledBuffer[im].g = mRgb.g; ledBuffer[im].b = mRgb.b;
        }
    }
}
