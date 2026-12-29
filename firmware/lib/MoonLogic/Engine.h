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
// How full the moon looks on the ring: 0 at new moon, 1 at full moon
float moonFullness(float moonPhase);
// What to multiply the hands' width either side of the middle, and their brightness, by. Both
// are 1 unless the hands follow the moon
float handWidthScale(const ConfigSettings &config, float moonPhase);
float handBrightnessScale(const ConfigSettings &config, float moonPhase);

// Where the hour and minute hands are, and how many LEDs each covers either side of its middle.
// Part of an LED means a faint one at each end. The narrowest hand is drawn on top. If both have
// the same middle, the one beneath shows for at least one LED each side.
struct Hands {
    int hourLED, minuteLED;
    float hourSide, minuteSide;
};
Hands placeHands(int hour, float minute, int ledCount, const ConfigSettings &config, float widthScale = 1.0f);
// How strongly a hand shows on an LED this far from its middle: 1 = solid, 0 = not at all
float handStrength(int distance, float side);
// How much of the second hand shows on this LED: 0 if a narrower hand covers it, usually 1
float secondHandShows(const Hands &hands, int led, int ledCount, float secondSide);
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