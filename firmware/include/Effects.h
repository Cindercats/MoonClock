#ifndef EFFECTS_H
#define EFFECTS_H

#include <FastLED.h>
#include "Config.h"

// One bit per effect in config.effectFlags
#define EFFECT_STARS 1
#define EFFECT_SHOOTING 2
#define EFFECT_CHIME 4
#define EFFECT_GLOW 8
#define EFFECT_FULLMOON 16
#define EFFECT_TIMER 32      // only used for the test button

#define EFFECT_DATES 64      // Christmas, New Year and your own dates
#define EFFECT_XMAS 128      // only used for the test button
#define EFFECT_NEWYEAR 256   // only used for the test button
#define EFFECT_BIRTHDAY 1024 // a surprise, deliberately not shown on the web page
#define EFFECT_RAIN 512

void setTimer(long seconds);  // 0 cancels
long timerRemaining();        // seconds left, 0 if no timer
bool ringBusy();              // true while a timer or celebration has the ring

void requestDemo(int effect);  // called by the web page's test buttons
bool updateEffects(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, bool force = false);

#endif
