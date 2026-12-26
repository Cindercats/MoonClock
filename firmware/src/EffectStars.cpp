#include "EffectParts.h"

// --- Twinkling stars settings ---
const int MAX_STARS = 8;                  // most stars visible at once

struct Star { int led; unsigned long start; unsigned long life; int peak; };
static Star stars[MAX_STARS];             // life == 0 means the slot is free

// --- Shooting star settings ---
// Chosen on the design ring, and scaled to suit others (Ring.h)
const float SPEED = 0.07f;                // LEDs per millisecond
const int TAIL = 14;                      // tail length in LEDs

struct Meteor { bool active; unsigned long start; int from, dir, length; };
static Meteor meteor = { false, 0, 0, 1, 0 };

// True within two days of the peak of a main annual meteor shower
bool isMeteorShower(const Frame &f) {
    if (!f.when.known) return false;
    const struct tm &t = f.when.local;
    const int peaks[][2] = { {1,3}, {4,22}, {5,6}, {8,12}, {10,21}, {11,17}, {12,14}, {12,22} };
    for (auto &p : peaks) {
        if (t.tm_mon + 1 == p[0] && abs(t.tm_mday - p[1]) <= 2) return true;
    }
    return false;
}

void launchMeteor(unsigned long now, int count) {
    meteor = { true, now, (int)random(count), random(2) ? 1 : -1, ringLength(random(40, 75), count) };
}

void stopMeteor() { meteor.active = false; }
bool meteorActive() { return meteor.active; }

// Draws the head and tail, passing behind the moon and hands
void drawMeteor(const Frame &f, bool demo) {
    const int tail = ringLength(TAIL, f.count);
    const int peak = demo ? 220 : constrain((int)(400 * f.config.brightnessNight), 30, 255);
    float head = (f.now - meteor.start) * SPEED * ringScale(f.count);
    if (head > meteor.length + tail) { meteor.active = false; return; }
    for (int k = 0; k < tail; k++) {
        int pos = (int)head - k;
        if (pos < 0 || pos > meteor.length) continue;
        int idx = ringIndex(meteor.from + meteor.dir * pos, f.count);
        if (!demo && f.clock[idx]) continue;  // a test has nothing to hide behind
        float fade = 1.0f - k / (float)tail;
        int v = (int)(peak * fade * fade);
        f.leds[idx] = remapColorWW(v, v, v);
    }
}

void clearStars() {
    for (Star &s : stars) s.life = 0;
}

// Twinkles the stars: each fades in and out on its own
void drawStars(const Frame &f, bool demo) {
    for (Star &s : stars) {
        if (s.life && f.now - s.start >= s.life) s.life = 0;

        // Now and then start a new star in a free slot
        if (!s.life && random(100) < (demo ? 8 : 1)) {
            s.led = random(f.count);
            s.start = f.now;
            s.life = random(1200, 3500);
            s.peak = demo ? random(60, 140)
                          : max(8, (int)(255 * f.config.brightnessNight * random(40, 101) / 100));
        }
        if (!s.life) continue;

        // Only draw on dark sky, one LED clear of the moon and hands
        if (f.leds[s.led] || f.clock[(s.led + 1) % f.count] || f.clock[(s.led + f.count - 1) % f.count]) {
            if (!demo) continue;
        }
        float wave = sinf(PI * (f.now - s.start) / (float)s.life);  // fade in and out
        int v = (int)(s.peak * wave * wave);
        f.leds[s.led] = remapColorWW(v * 4 / 5, v * 9 / 10, v);  // slightly blue white
    }
}
