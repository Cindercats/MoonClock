#ifndef ENGINE_H
#define ENGINE_H

#include <Arduino.h>
#include "Config.h"

struct RGBColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

RGBColor hexToRgb(const char* hex);
float calculateCurrentBrightness(int hour, int minute, ConfigSettings config);
void generateLEDStripBuffer(int hour, int minute, float moonPhase, RGBColor* ledBuffer, int ledCount, ConfigSettings config);

#endif
