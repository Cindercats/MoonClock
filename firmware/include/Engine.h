#ifndef ENGINE_H
#define ENGINE_H

#include <Arduino.h>
#include <time.h>  // CHANGED: for time_t
#include "Config.h"

struct RGBColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

RGBColor hexToRgb(const char* hex);
// CHANGED: today's day and night start times, in local minutes after midnight
void getDayNightTimes(const ConfigSettings &config, int &dayStart, int &nightStart);
// CHANGED: direction of the moon's lit side, in degrees clockwise from the top
float getLiveMoonAngle(float latitude, float longitude, time_t now);
float calculateCurrentBrightness(int hour, int minute, ConfigSettings config);
// CHANGED: minute can be a fraction, so the hands can sweep
void generateLEDStripBuffer(int hour, float minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config);

#endif