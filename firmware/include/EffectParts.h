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
#include "TimeUtil.h"
#include "Pagan.h"

extern CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b);  // in main.cpp

// --- EffectStars.cpp: twinkling stars and shooting stars ---
bool isNight(const ConfigSettings &config);
void clearStars();
void drawStars(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int count,
               unsigned long now, bool demo);
bool isMeteorShower();
void launchMeteor(unsigned long now, int count);
void stopMeteor();
bool meteorActive();
void drawMeteor(CRGB *leds, const CRGB *sky, unsigned long now, int count, int peak);

// --- EffectChime.cpp: hourly chime ---
void startChime(int hour, unsigned long now);
void stopChime();
bool chimeActive();
void checkChime(const ConfigSettings &config, unsigned long now);
void drawChime(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, unsigned long now);

// --- EffectGlow.cpp: sunrise and sunset glow ---
float glowLevel(const ConfigSettings &config, bool &dusk);
void drawGlow(CRGB *leds, int count, float level, bool dusk);

// --- EffectFullMoon.cpp: full moon shimmer ---
bool isFullMoon(const ConfigSettings &config);
void drawFullMoon(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int count,
                  unsigned long now, bool test);

// --- EffectTimer.cpp: countdown timer ---
void startTimerTest(unsigned long now);       // the web page's 12 second test
void applyTimerRequest(unsigned long now);    // starts or cancels a timer the web page asked for
bool timerRunning();
bool timerActive();   // running, or one is about to start
void drawTimer(CRGB *leds, int count, unsigned long now);

// --- EffectShows.cpp: celebrations (dates, Christmas, New Year, birthday) and rain ---
bool showActive();
void stopShow();
void startShow(int type, unsigned long start, unsigned long length, const char *hex);
unsigned long showStartTime();
void checkDates(const ConfigSettings &config, unsigned long now);
void checkRain(const ConfigSettings &config, unsigned long now);
void startRainTest(const ConfigSettings &config, unsigned long now);
void startSnowTest(const ConfigSettings &config, unsigned long now);
void startDateTest(int type, const ConfigSettings &config, unsigned long now);
// Draws the running show over the clock and shows it. False once it has finished.
bool updateShow(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int count, unsigned long now);

// --- EffectPagan.cpp: the pagan days (festivals, blood moons, blue moons, supermoons) ---
void checkPagan(const ConfigSettings &config, unsigned long now);
void startPaganTest(int kind, unsigned long now);
void drawPagan(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int count,
               unsigned long now, unsigned long age);

#endif
