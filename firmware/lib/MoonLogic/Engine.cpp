#include "Engine.h"
#include "TimeUtil.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

void mapTimeToLEDIndices(int hour, float minute,  // CHANGED: fractional minute
                          int ledCount, int &hourLED, int &minuteLED) {
    float h6 = ((hour - 6 + 12) % 12) + minute / 60.0;
    hourLED = (int)round((h6 / 12.0) * ledCount) % ledCount;
    minuteLED = (int)round((minute / 60.0 * ledCount) + (ledCount / 2)) % ledCount;
    if (hourLED < 0) hourLED = 0;
    if (hourLED >= ledCount) hourLED = ledCount - 1;
    if (minuteLED < 0) minuteLED = 0;
    if (minuteLED >= ledCount) minuteLED = ledCount - 1;
}

// Today's day and night start times in local minutes after midnight: civil dawn
// and dusk for the chosen location, or the manual times
void getDayNightTimes(const ConfigSettings &config, int &dayStart, int &nightStart) {
    dayStart = config.dayStartMinutes;
    nightStart = config.nightStartMinutes;
    if (config.useManualDayNight) return;

    time_t now = time(nullptr);
    struct tm local, utc;
    localTimeOf(now, local);
    utcTimeOf(now, utc);
    if (local.tm_year < 120) return;  // time not synced yet, use the manual times

    // Difference between local and UTC time, which covers summer time
    int offset = (local.tm_hour * 60 + local.tm_min) - (utc.tm_hour * 60 + utc.tm_min);
    if (offset > 720) offset -= 1440;
    if (offset < -720) offset += 1440;

    int dawn, dusk;
    civilTwilight(config.latitude, config.longitude, local.tm_yday, offset, dawn, dusk);
    dayStart = dawn;
    nightStart = dusk;
}

float calculateCurrentBrightness(int hour, int minute, const ConfigSettings &config) {
    int dayStart, nightStart;
    getDayNightTimes(config, dayStart, nightStart);
    return rampedBrightness(hour * 60 + minute, dayStart, nightStart, config.brightnessDay, config.brightnessNight);
}

void generateLEDStripBuffer(int hour, float minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config) {
    for (int i = 0; i < ledCount; i++) {
        ledBuffer[i].r = 0;
        ledBuffer[i].g = 0;
        ledBuffer[i].b = 0;
    }

    float illumRatio = 1.0f - fabsf(1.0f - (2.0f * moonPhase));
    int activeArcCount = (int)round(illumRatio * ledCount);

    if (activeArcCount > 0) {
        // CHANGED: follow the live moon unless the manual angle is selected
        float targetAngle = config.moonArcAngleOffset;
        time_t now = time(nullptr);
        if (!config.useManualArcAngle && now > 1577836800) {  // only once time has synced
            targetAngle = getLiveMoonAngle(config.latitude, config.longitude, now);
        }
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