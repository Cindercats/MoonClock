#ifndef ENGINE_H
#define ENGINE_H

#include <stdint.h>
#include <time.h>
#include "Astro.h"  // moon, sun and day/night maths
#include "Config.h"

struct RGBColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

RGBColor hexToRgb(const char* hex);
// Which LEDs the hour and minute hands are on. The minute can be a fraction.
void mapTimeToLEDIndices(int hour, float minute, int ledCount, int &hourLED, int &minuteLED);
// CHANGED: today's day and night start times, in local minutes after midnight
void getDayNightTimes(const ConfigSettings &config, int &dayStart, int &nightStart);
float calculateCurrentBrightness(int hour, int minute, const ConfigSettings &config);
// CHANGED: minute can be a fraction, so the hands can sweep
void generateLEDStripBuffer(int hour, float minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config);

#endif