#ifndef EFFECTS_H
#define EFFECTS_H

#include <FastLED.h>
#include "Config.h"
#include "EffectIds.h"  // the EFFECT_* numbers

void setTimer(long seconds);  // 0 cancels
long timerRemaining();        // seconds left, 0 if no timer
bool ringBusy();              // true while a timer or celebration has the ring

void requestDemo(int effect);  // called by the web page's test buttons
bool updateEffects(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, bool force = false);

#endif
