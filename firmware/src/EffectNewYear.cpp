#include "EffectParts.h"

// --- New Year ---
const unsigned long COUNTDOWN_MS = 10000;  // from 23:59:50
const unsigned long FIREWORKS_MS = 60000;  // after midnight

// The countdown ignores the chime hours and the brightness
static bool due(const Frame &f) {
    const struct tm &t = f.when.local;
    return (f.config.effectFlags & EFFECT_DATES) && f.when.known && !f.when.manual && t.tm_mon == 11 &&
           t.tm_mday == 31 && t.tm_hour == 23 && t.tm_min == 59 && t.tm_sec >= 50;
}

static void start(const Frame &f, Play &play) {
    play.length = COUNTDOWN_MS + (play.test ? 10000 : FIREWORKS_MS);
    // if something else held it up, join the countdown part-way
    if (!play.test) play.start -= (f.when.local.tm_sec - 50) * 1000UL;
}

// Ten second countdown from the top, then bursts of colour
static bool draw(const Frame &f, const Play &play) {
    unsigned long age = play.age(f);
    if (age < COUNTDOWN_MS) {
        int left = 10 - age / 1000;
        fill_solid(f.leds, NUM_LEDS, CRGB::Black);
        for (int p = 0; p < f.count * left / 10; p++) {
            f.leds[(f.count / 2 + p) % f.count] = remapColorWW(120, 85, 20);
        }
        return true;
    }
    static struct { int centre; unsigned long start; CRGB colour; } bursts[5];
    static unsigned long lastBurst = 0;
    static int next = 0;
    fadeToBlackBy(f.leds, NUM_LEDS, 40);
    if (f.now - lastBurst > 300) {
        lastBurst = f.now;
        CRGB c = CHSV(random(256), 230, 150);
        bursts[next] = { (int)random(f.count), f.now, remapColorWW(c.r, c.g, c.b) };
        next = (next + 1) % 5;
    }
    const int widest = ringLength(18, f.count);
    for (auto &b : bursts) {
        int radius = (int)((f.now - b.start) * ringScale(f.count) / 35);
        if (!b.start || radius > widest) continue;
        f.leds[ringIndex(b.centre + radius, f.count)] = b.colour;
        f.leds[ringIndex(b.centre - radius, f.count)] = b.colour;
    }
    return true;
}

const Effect newYearEffect = { "newyear", ROLE_SHOW, due, start, draw, nullptr };
