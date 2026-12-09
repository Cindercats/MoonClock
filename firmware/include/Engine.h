#ifndef ENGINE_H
#define ENGINE_H

#include "Config.h"

// Light Weight representation of Color for engine calculations
struct RGBColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

// Core calculations and algorithm functions
RGBColor hexToRgb(const char* hexStr);

void mapTimeToLEDIndices(int hour, int minute, int ledCount, int &hourLED, int &minuteLED);

float calculateCurrentBrightness(int hour, int minute, ConfigSettings config);

void generateLEDStripBuffer(int hour, int minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config);

#endif // ENGINE_H