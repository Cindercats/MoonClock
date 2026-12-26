#ifndef EFFECTS_H
#define EFFECTS_H

#include <FastLED.h>
#include "Config.h"
#include "EffectIds.h"  // the EFFECT_* numbers

void setTimer(long seconds);  // 0 cancels
long timerRemaining();        // seconds left, 0 if no timer
bool ringBusy();              // true while a timer or celebration has the ring

// The web page's test buttons. findEffectTest turns a name such as "rain" or "pagan3" into the
// number requestEffectTest needs, or -1. It only reads fixed data, so any task may call it.
int findEffectTest(const char *name);
void requestEffectTest(int test);

bool updateEffects(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, bool force = false);

#endif
