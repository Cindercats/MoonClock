#include "Engine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>  // CHANGED: needed for today's date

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

// CHANGED: new function. Civil dawn and dusk (sun 6 degrees below the horizon)
void getDayNightTimes(const ConfigSettings &config, int &dayStart, int &nightStart) {
    dayStart = config.dayStartMinutes;
    nightStart = config.nightStartMinutes;
    if (config.useManualDayNight) return;

    time_t now = time(nullptr);
    struct tm local, utc;
    localtime_r(&now, &local);
    gmtime_r(&now, &utc);
    if (local.tm_year < 120) return;  // time not synced yet, use the manual times

    // Difference between local and UTC time, which covers BST
    int offset = (local.tm_hour * 60 + local.tm_min) - (utc.tm_hour * 60 + utc.tm_min);
    if (offset > 720) offset -= 1440;
    if (offset < -720) offset += 1440;

    const double RAD = M_PI / 180.0;
    double g = 2.0 * M_PI * local.tm_yday / 365.0;
    double eqTime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g)
                    - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g));
    double decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g)
                  - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
                  - 0.002697 * cos(3 * g) + 0.00148 * sin(3 * g);
    double lat = config.latitude * RAD;
    double cosH = cos(96.0 * RAD) / (cos(lat) * cos(decl)) - tan(lat) * tan(decl);

    if (cosH < -1.0) { dayStart = 0; nightStart = 1440; return; }  // never dark
    if (cosH > 1.0) { dayStart = 0; nightStart = 0; return; }      // never light

    double h = acos(cosH) / RAD;
    int dawn = (int)round(720 - 4 * (config.longitude + h) - eqTime) + offset;
    int dusk = (int)round(720 - 4 * (config.longitude - h) - eqTime) + offset;
    dayStart = (dawn + 1440) % 1440;
    nightStart = (dusk + 1440) % 1440;
}

// CHANGED: new function, low precision sun and moon positions
float getLiveMoonAngle(float latitude, float longitude, time_t now) {
    const double RAD = M_PI / 180.0;
    double d = now / 86400.0 - 10957.5;  // days since 1 Jan 2000, 12:00 UTC
    double tilt = (23.439 - 0.0000004 * d) * RAD;

    // Sun
    double g = (357.528 + 0.9856003 * d) * RAD;
    double sunLon = (280.460 + 0.9856474 * d + 1.915 * sin(g) + 0.020 * sin(2 * g)) * RAD;
    double sunRa = atan2(cos(tilt) * sin(sunLon), cos(sunLon));
    double sunDec = asin(sin(tilt) * sin(sunLon));

    // Moon
    double lon = (218.316 + 13.176396 * d + 6.289 * sin((134.963 + 13.064993 * d) * RAD)) * RAD;
    double lat = 5.128 * sin((93.272 + 13.229350 * d) * RAD) * RAD;
    double ra = atan2(sin(lon) * cos(tilt) - tan(lat) * sin(tilt), cos(lon));
    double dec = asin(sin(lat) * cos(tilt) + cos(lat) * sin(tilt) * sin(lon));

    // Direction of the lit side from celestial north
    double limb = atan2(cos(sunDec) * sin(sunRa - ra),
                        sin(sunDec) * cos(dec) - cos(sunDec) * sin(dec) * cos(sunRa - ra));
    // Tilt of the moon as seen from this location right now
    double hourAngle = fmod(280.46061837 + 360.98564736629 * d + longitude, 360.0) * RAD - ra;
    double tiltAngle = atan2(sin(hourAngle),
                             tan(latitude * RAD) * cos(dec) - sin(dec) * cos(hourAngle));

    double angle = fmod((tiltAngle - limb) / RAD + 720.0, 360.0);
    return (float)angle;
}

float calculateCurrentBrightness(int hour, int minute, ConfigSettings config) {
    if (config.timerScheduleEnabled) {
        int off = config.timerOffHour;
        int on = config.timerOnHour;
        bool isOff = (off < on) ? (hour >= off && hour < on) : (hour >= off || hour < on);
        if (isOff) return 0.0f;
    }
    // CHANGED: dawn/dusk or manual times replace the fixed 06:00 and 18:00
    int dayStart, nightStart;
    getDayNightTimes(config, dayStart, nightStart);
    int t = hour * 60 + minute;
    bool isDay = (dayStart <= nightStart) ? (t >= dayStart && t < nightStart)
                                          : (t >= dayStart || t < nightStart);

    // CHANGED: change gradually over the 10 minutes around dawn and dusk (the same
    // window as the glow), instead of jumping from the night to the day level
    const int RAMP = 5;  // minutes either side
    int length = (nightStart - dayStart + 1440) % 1440;
    float night = config.brightnessNight, day = config.brightnessDay;
    if (nightStart != dayStart && length != 0) {
        // minutes since the switchover, wrapping across midnight
        int sinceDawn = ((t - dayStart + 720 + 1440) % 1440) - 720;
        int sinceDusk = ((t - nightStart + 720 + 1440) % 1440) - 720;
        float x = -1.0f;  // 0 = night level, 1 = day level
        if (abs(sinceDawn) < RAMP) x = (sinceDawn + RAMP) / (2.0f * RAMP);
        else if (abs(sinceDusk) < RAMP) x = 1.0f - (sinceDusk + RAMP) / (2.0f * RAMP);
        if (x >= 0.0f) {
            // steps look even to the eye when the change is multiplied rather than added
            if (night > 0.0f && day > 0.0f) return night * powf(day / night, x);
            return night + (day - night) * x;
        }
    }
    return isDay ? day : night;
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