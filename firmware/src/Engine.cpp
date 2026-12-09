#include "Engine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Converts hexadecimal string color (e.g. "#FF0000") to RGB representation
RGBColor hexToRgb(const char* hexStr) {
    RGBColor color = {0, 0, 0};
    if (!hexStr || hexStr[0] != '#') return color;
    long number = strtol(&hexStr[1], NULL, 16);
    color.r = (number >> 16) & 0xFF;
    color.g = (number >> 8) & 0xFF;
    color.b = number & 0xFF;
    return color;
}

// Maps standard hour/minute configurations to precise LED ring indices (0 is at 6 o'clock)
void mapTimeToLEDIndices(int hour, int minute, int ledCount, int &hourLED, int &minuteLED) {
    float hourFraction = ((hour - 6 + 12) % 12) + (minute / 60.0);
    hourLED = (int)round((hourFraction / 12.0) * ledCount) % ledCount;
    minuteLED = (int)round(((minute / 60.0) * ledCount) + (ledCount / 2)) % ledCount;
}

// Calculates smooth brightness based on dawn/dusk curves and timer scheduler override
float calculateCurrentBrightness(int hour, int minute, ConfigSettings config) {
    if (config.timerScheduleEnabled) {
        int off = config.timerOffHour;
        int on = config.timerOnHour;
        bool isOff = false;
        if (off < on) {
            isOff = (hour >= off && hour < on);
        } else {
            isOff = (hour >= off || hour < on);
        } 
        if (isOff) return 0.0f;
    }

    float timeFraction = hour + (minute / 60.0f);
    float dawn = 6.5f;
    float dusk = 18.5f;
    float transitionHours = 1.0f;

    if (timeFraction >= dusk && timeFraction < dusk + transitionHours) {
        float progress = (timeFraction - dusk) / transitionHours;
        return config.brightnessDay - (config.brightnessDay - config.brightnessNight) * progress;
    } else if (timeFraction >= dawn - transitionHours && timeFraction < dawn) {
        float progress = (timeFraction - (dawn - transitionHours)) / transitionHours;
        return config.brightnessNight + (config.brightnessDay - config.brightnessNight) * progress;
    } else if (timeFraction >= dusk + transitionHours || timeFraction < dawn - transitionHours) {
        return config.brightnessNight;
    }
    return config.brightnessDay;
}

// Renders entire frame layers sequentially into a light-weight buffer for FastLED consumption
void generateLEDStripBuffer(int hour, int minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config) {
    // Initialize strip output buffer to off
    for (int i = 0; i < ledCount; i++) {
        ledBuffer[i] = {0, 0, 0};
    }

    // 1. Layer 0: Moon Arc Rendering
    float illumRatio = 1.0f - fabsf(1.0f - (2.0f * moonPhase));
    int activeArcCount = (int)round(illumRatio * ledCount);

    if (activeArcCount > 0) {
        float targetAngle = config.moonArcAngleOffset;

        if (config.moonArcRotationEnabled) {
            float totalHours = hour + (minute / 60.0f);
            float rotationProgress = fmodf(totalHours, config.moonArcRotationPeriod) / config.moonArcRotationPeriod;
            float rotationAngle = rotationProgress * 360.0f;
            if (strcmp(config.moonArcRotationDirection, "cw") == 0) {
                targetAngle = fmodf(targetAngle + rotationAngle, 360.0f);
            } else {
                targetAngle = fmodf(targetAngle - rotationAngle + 360.0f, 360.0f);
            }
        }

        int centerIndex = (int)round(((fmodf(targetAngle + 180.0f, 360.0f)) / 360.0f) * ledCount) % ledCount;
        int halfSpan = activeArcCount / 2;
        RGBColor moonRgb = hexToRgb(config.colorMoonArc);
        int fadeWidth = 20;

        for (int i = -halfSpan; i <= halfSpan; i++) {
            int idx = (centerIndex + i + ledCount) % ledCount;
            float intensity = 1.0f;
            if (activeArcCount < ledCount) {
                int distFromEnd = halfSpan - abs(i);
                if (distFromEnd < fadeWidth) {
                    intensity = (float)distFromEnd / fadeWidth;
                }
            }
            ledBuffer[idx] = {
                (uint8_t)round(moonRgb.r * intensity),
                (uint8_t)round(moonRgb.g * intensity),
                (uint8_t)round(moonRgb.b * intensity)
            };
        }
    }

    // 2. Layer 1: Hour and Minute Hands
    if (config.clockEnabled) {
        int ih, im;
        mapTimeToLEDIndices(hour, minute, ledCount, ih, im);
        RGBColor hRgb = hexToRgb(config.colorHour);
        RGBColor mRgb = hexToRgb(config.colorMinute);

        if (ih != im) {
            ledBuffer[ih] = hRgb;
            ledBuffer[im] = mRgb;
        } else {
            ledBuffer[im] = mRgb;
            RGBColor fadedHour = {
                (uint8_t)round(hRgb.r * 0.6f),
                (uint8_t)round(hRgb.g * 0.6f),
                (uint8_t)round(hRgb.b * 0.6f)
            };
            ledBuffer[(im - 1 + ledCount) % ledCount] = fadedHour;
            ledBuffer[(im + 1) % ledCount] = fadedHour;
        }
    }
}