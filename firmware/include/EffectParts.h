#ifndef EFFECT_PARTS_H
#define EFFECT_PARTS_H

// What the effect files share. Each effect lives in its own file; Effects.cpp
// decides which one is drawn. To add an effect: write its file, declare its
// functions here, and give it a place in updateEffects (Effects.cpp).

#include <Arduino.h>
#include <time.h>
#include <math.h>
#include "Effects.h"
#include "Engine.h"
#include "Ring.h"
#include "Schedule.h"
#include "Pagan.h"

extern CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b);  // in ClockRender.cpp

// --- EffectFrame.cpp: what every effect needs to know, worked out once for each frame ---
struct Frame {
    CRGB *leds;                    // draw here
    const CRGB *clock;             // the clock without any effects
    const ConfigSettings &config;
    int count;                     // LEDs on this ring
    unsigned long now;             // millis()
    Moment when;                   // the real time, and what decides whether effects may play
    int dayStart, nightStart;      // today's, in minutes after midnight
    bool night;                    // dark outside, and the clock is not at zero brightness
    bool fullMoon;                 // tonight is the night of the full moon
    int hourLED = -10, minuteLED = -10;  // the hands, or -10 if they are not shown

    Frame(CRGB *leds, const CRGB *clock, const ConfigSettings &config, unsigned long now);
    void startFromClock() const;   // begin with the clock's own picture
    bool onHand(int i) const { return nearHand(i, count, hourLED, minuteLED); }  // leave these LEDs alone
    float level(float least) const;  // the clock's brightness, but not below least

private:
    float brightnessAt(int minutes, int dayStart, int nightStart) const;
};

// --- EffectStars.cpp: twinkling stars and shooting stars ---
void clearStars();
void drawStars(const Frame &f, bool demo);
bool isMeteorShower(const Frame &f);
void launchMeteor(unsigned long now, int count);
void stopMeteor();
bool meteorActive();
void drawMeteor(const Frame &f, bool demo);

// --- EffectChime.cpp: hourly chime ---
void startChime(int hour, unsigned long now);
void stopChime();
bool chimeActive();
void checkChime(const Frame &f);
void drawChime(const Frame &f);

// --- EffectGlow.cpp: sunrise and sunset glow ---
float glowLevel(const Frame &f, bool &dusk);
void drawGlow(const Frame &f, float level, bool dusk);

// --- EffectFullMoon.cpp: full moon shimmer ---
bool isFullMoon(const ConfigSettings &config);
void drawFullMoon(const Frame &f, bool test);

// --- EffectTimer.cpp: countdown timer ---
void startTimerTest(unsigned long now);       // the web page's 12 second test
void applyTimerRequest(unsigned long now);    // starts or cancels a timer the web page asked for
bool timerRunning();
bool timerActive();   // running, or one is about to start
void drawTimer(const Frame &f);

// --- EffectShows.cpp: celebrations (dates, Christmas, New Year, birthday) and rain ---
bool showActive();
void stopShow();
void startShow(int type, unsigned long start, unsigned long length, const char *hex);
void checkDates(const Frame &f);
void checkRain(const Frame &f);
void startRainTest(const Frame &f);
void startSnowTest(const Frame &f);
void startDateTest(int type, const Frame &f);
// Draws the running show over the clock and shows it. False once it has finished.
bool updateShow(const Frame &f);

// --- EffectPagan.cpp: the pagan days (festivals, blood moons, blue moons, supermoons) ---
void checkPagan(const Frame &f);
void startPaganTest(int kind, unsigned long now);
void drawPagan(const Frame &f, unsigned long age);

#endif
