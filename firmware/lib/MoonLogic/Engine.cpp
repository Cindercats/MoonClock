#include "Engine.h"
#include "TimeUtil.h"
#include "Ring.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Moon level relative to the hands (0.0-1.0), lower = dimmer moon
const float MOON_LEVEL = 0.5f;

// Draws a hand centred on one LED, over what is there already
static void drawHand(RGBColor* ledBuffer, int ledCount, int centre, float side, RGBColor col) {
    const int reach = (int)ceilf(side);
    for (int i = -reach; i <= reach; i++) {
        const float k = handStrength(abs(i), side);
        RGBColor &led = ledBuffer[ringIndex(centre + i, ledCount)];
        led.r = (uint8_t)(led.r + (col.r - led.r) * k);
        led.g = (uint8_t)(led.g + (col.g - led.g) * k);
        led.b = (uint8_t)(led.b + (col.b - led.b) * k);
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

void mapTimeToLEDIndices(int hour, float minute,
                          int ledCount, int &hourLED, int &minuteLED) {
    float h6 = ((hour - 6 + 12) % 12) + minute / 60.0;
    hourLED = (int)round((h6 / 12.0) * ledCount) % ledCount;
    minuteLED = (int)round((minute / 60.0 * ledCount) + (ledCount / 2)) % ledCount;
    if (hourLED < 0) hourLED = 0;
    if (hourLED >= ledCount) hourLED = ledCount - 1;
    if (minuteLED < 0) minuteLED = 0;
    if (minuteLED >= ledCount) minuteLED = ledCount - 1;
}

float moonFullness(float moonPhase) { return 1.0f - fabsf(1.0f - (2.0f * moonPhase)); }

float handWidthScale(const ConfigSettings &config, float moonPhase) {
    return config.dynamicWidth ? moonFullness(moonPhase) : 1.0f;
}

float handBrightnessScale(const ConfigSettings &config, float moonPhase) {
    if (!config.dynamicBrightness || config.useManualHands) return 1.0f;
    return config.newMoonLevel + (1.0f - config.newMoonLevel) * moonFullness(moonPhase);
}

Hands placeHands(int hour, float minute, int ledCount, const ConfigSettings &config, float widthScale) {
    Hands h;
    mapTimeToLEDIndices(hour, minute, ledCount, h.hourLED, h.minuteLED);
    h.hourSide = config.hourWidth / 2 * widthScale;
    h.minuteSide = config.minuteWidth / 2 * widthScale;
    if (h.hourLED == h.minuteLED) {
        if (h.hourSide >= h.minuteSide) h.hourSide = fmaxf(h.hourSide, h.minuteSide + 1);
        else h.minuteSide = fmaxf(h.minuteSide, h.hourSide + 1);
    }
    return h;
}

float handStrength(int distance, float side) {
    if (distance == 0) return 1.0f;
    float k = side - distance + 1;
    if (k <= 0) return 0.0f;
    return k >= 1 ? 1.0f : k * k;  // curved so the change looks gradual to the eye
}

float secondHandShows(const Hands &h, int led, int ledCount, float secondSide) {
    float shows = 1.0f;
    if (h.hourSide < secondSide) shows *= 1 - handStrength(circularDistance(led, h.hourLED, ledCount), h.hourSide);
    if (h.minuteSide < secondSide) shows *= 1 - handStrength(circularDistance(led, h.minuteLED, ledCount), h.minuteSide);
    return shows;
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

static float brightnessNow(int hour, int minute, const ConfigSettings &config, float day, float night) {
    int dayStart, nightStart;
    getDayNightTimes(config, dayStart, nightStart);
    return rampedBrightness(hour * 60 + minute, dayStart, nightStart, day, night);
}

float calculateCurrentBrightness(int hour, int minute, const ConfigSettings &config) {
    return brightnessNow(hour, minute, config, config.brightnessDay, config.brightnessNight);
}

float calculateHandBrightness(int hour, int minute, const ConfigSettings &config) {
    if (config.useManualHands) return config.manualHands;
    return brightnessNow(hour, minute, config, config.brightnessHandsDay, config.brightnessHandsNight);
}

int secondHandLED(float seconds, int ledCount) {
    // the same scale as the minute hand: LED 0 is at the bottom and 0 seconds is at the top
    return ringIndex((int)floorf(seconds / 60.0f * ledCount) + ledCount / 2, ledCount);
}

static RGBColor scaled(RGBColor c, float level) {
    c.r = (uint8_t)(c.r * level);
    c.g = (uint8_t)(c.g * level);
    c.b = (uint8_t)(c.b * level);
    return c;
}

void generateLEDStripBuffer(int hour, float minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config,
                            float moonLevel, float handLevel) {
    for (int i = 0; i < ledCount; i++) {
        ledBuffer[i].r = 0;
        ledBuffer[i].g = 0;
        ledBuffer[i].b = 0;
    }

    float illumRatio = moonFullness(moonPhase);
    int activeArcCount = (int)round(illumRatio * ledCount);

    if (activeArcCount > 0) {
        // Follow the live moon unless the manual angle is selected
        float targetAngle = config.moonArcAngleOffset;
        time_t now = time(nullptr);
        if (!config.useManualArcAngle && now > 1577836800) {  // only once time has synced
            targetAngle = getLiveMoonAngle(config.latitude, config.longitude, now);
        }
        int centerIndex = (int)(((targetAngle + 180.0) / 360.0) * ledCount) % ledCount;
        int halfSpan = activeArcCount / 2;

        const int fadeWidth = ringLength(35, ledCount);  // in LEDs at each end
        for (int i = -halfSpan; i <= halfSpan; i++) {
            int idx = (centerIndex + i + ledCount) % ledCount;
            if (idx < 0) idx = 0;
            if (idx >= ledCount) idx = ledCount - 1;
            float intensity = 1.0f;
            if (activeArcCount < ledCount && halfSpan - abs(i) < fadeWidth) {
                intensity = (halfSpan - abs(i)) / (float)fadeWidth;
                intensity *= intensity;  // curved so the fade looks gradual to the eye
            }
            intensity *= MOON_LEVEL;  // dim the moon so the hands stand out
            RGBColor moonCol = hexToRgb(config.colorMoon);
            ledBuffer[idx].r = (uint8_t)(moonCol.r * intensity);
            ledBuffer[idx].g = (uint8_t)(moonCol.g * intensity);
            ledBuffer[idx].b = (uint8_t)(moonCol.b * intensity);
            ledBuffer[idx] = scaled(ledBuffer[idx], moonLevel);
        }
    }

    if (config.clockEnabled) {
        const Hands h = placeHands(hour, minute, ledCount, config, handWidthScale(config, moonPhase));
        RGBColor hRgb = scaled(hexToRgb(config.colorHour), handLevel);
        RGBColor mRgb = scaled(hexToRgb(config.colorMinute), handLevel);

        // The narrowest goes on top, or the minute hand if they are the same
        if (h.hourSide >= h.minuteSide) drawHand(ledBuffer, ledCount, h.hourLED, h.hourSide, hRgb);
        drawHand(ledBuffer, ledCount, h.minuteLED, h.minuteSide, mRgb);
        if (h.hourSide < h.minuteSide) drawHand(ledBuffer, ledCount, h.hourLED, h.hourSide, hRgb);
    }
}