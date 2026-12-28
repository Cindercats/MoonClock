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
// Today's day and night start times, in local minutes after midnight
void getDayNightTimes(const ConfigSettings &config, int &dayStart, int &nightStart);
float calculateCurrentBrightness(int hour, int minute, const ConfigSettings &config);  // the moon and effects
float calculateHandBrightness(int hour, int minute, const ConfigSettings &config);
// The LED the second hand is on. The seconds can be a fraction, so it moves one LED at a time
int secondHandLED(float seconds, int ledCount);
// Draws the moon, and the hour and minute hands. The minute can be a fraction, so the hands
// can sweep. The levels (0.0 to 1.0) are the brightness of each part
void generateLEDStripBuffer(int hour, float minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config,
                            float moonLevel = 1.0f, float handLevel = 1.0f);

#endif