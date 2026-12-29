#ifndef EFFECT_PARTS_H
#define EFFECT_PARTS_H

// What the effect files share. Every effect has the same shape, described by an Effect
// below, and lives in its own file. Effects.cpp lists them and decides which are drawn.

#include <Arduino.h>
#include <time.h>
#include <math.h>
#include "Effects.h"
#include "Engine.h"
#include "Ring.h"
#include "Schedule.h"
#include "Pagan.h"

// In ClockRender.cpp
extern CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b);
extern int secondLED;              // the middle of the second hand, or -10 if it is not shown
extern float handScale;            // below 1 while the hands are narrower than their settings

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
    bool onHand(int i) const {     // leave these LEDs alone
        return nearHand(i, count, hourLED, minuteLED, handSide(config.hourWidth), handSide(config.minuteWidth)) ||
               (secondLED >= 0 && circularDistance(i, secondLED, count) <= handSide(config.secondWidth));
    }
    float level(float least) const;  // the clock's brightness, but not below least

private:
    static int handSide(int width) { return (int)ceilf(width / 2 * handScale); }
    float brightnessAt(int minutes, int dayStart, int nightStart) const;
};

// --- One showing of an effect ---
struct Play {
    unsigned long start = 0;   // when it began, in millis()
    unsigned long length = 0;  // how long it lasts, in milliseconds
    bool test = false;         // started by a test button
    int option = 0;            // the number after the test's name, such as 3 for "pagan3"
    unsigned long age(const Frame &f) const { return f.now - start; }
};

enum Role {
    ROLE_URGENT,  // takes over from anything else
    ROLE_SHOW,    // waits for its turn. The clock does not change its picture until it is over
    ROLE_GUEST,   // waits for its turn, but the clock keeps moving underneath
    ROLE_LAYER    // drawn over the clock for as long as it is due, together with other layers
};

struct Effect {
    const char *name;                             // for the web page's test button
    Role role;
    bool (*due)(const Frame &f);                  // should it play by itself now? Not asked during a test
    void (*start)(const Frame &f, Play &play);    // sets play.length. A layer needs it only to prepare a test
    bool (*draw)(const Frame &f, const Play &play);  // draws one frame. false = finished early
    void (*stop)();                               // forgets anything still moving. May be nullptr
};

const unsigned long LAYER_TEST_MS = 15000;        // how long a layer's test lasts

// Each is at the end of the file named here
extern const Effect timerEffect;                  // EffectTimer.cpp
extern const Effect newYearEffect;                // EffectNewYear.cpp
extern const Effect birthdayEffect;               // EffectBirthday.cpp
extern const Effect datesEffect, christmasEffect; // EffectDates.cpp
extern const Effect snowEffect, rainEffect;       // EffectRain.cpp
extern const Effect paganEffect;                  // EffectPagan.cpp
extern const Effect chimeEffect;                  // EffectChime.cpp
extern const Effect fullMoonEffect;               // EffectFullMoon.cpp
extern const Effect glowEffect;                   // EffectGlow.cpp
extern const Effect starsEffect, shootingEffect;  // EffectStars.cpp

bool isFullMoon(const ConfigSettings &config);    // EffectFullMoon.cpp
bool isBirthdayTime(const Frame &f);              // EffectBirthday.cpp
bool timerWaiting();                              // EffectTimer.cpp: one has been asked for but not started

#endif
