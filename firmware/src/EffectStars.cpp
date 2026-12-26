#include "EffectParts.h"

// --- Twinkling stars settings ---
const int MAX_STARS = 8;                  // most stars visible at once

struct Star { int led; unsigned long start; unsigned long life; int peak; };
static Star stars[MAX_STARS];             // life == 0 means the slot is free

// --- Shooting star settings ---
const float SPEED = 0.07f;                // LEDs per millisecond
const int TAIL = 14;                      // tail length in LEDs

struct Meteor { bool active; unsigned long start; int from, dir, length; };
static Meteor meteor = { false, 0, 0, 1, 0 };

// True within two days of the peak of a main annual meteor shower
bool isMeteorShower() {
    struct tm t = {};
    if (!getLocalTime(&t, 10)) return false;
    const int peaks[][2] = { {1,3}, {4,22}, {5,6}, {8,12}, {10,21}, {11,17}, {12,14}, {12,22} };
    for (auto &p : peaks) {
        if (t.tm_mon + 1 == p[0] && abs(t.tm_mday - p[1]) <= 2) return true;
    }
    return false;
}

void launchMeteor(unsigned long now, int count) {
    meteor = { true, now, (int)random(count), random(2) ? 1 : -1, (int)random(40, 75) };
}

void stopMeteor() { meteor.active = false; }
bool meteorActive() { return meteor.active; }

// Draws the head and tail, passing behind the moon and hands
void drawMeteor(CRGB *leds, const CRGB *sky, unsigned long now, int count, int peak) {
    float head = (now - meteor.start) * SPEED;
    if (head > meteor.length + TAIL) { meteor.active = false; return; }
    for (int k = 0; k < TAIL; k++) {
        int pos = (int)head - k;
        if (pos < 0 || pos > meteor.length) continue;
        int idx = ((meteor.from + meteor.dir * pos) % count + count) % count;
        if (sky && sky[idx]) continue;
        float fade = 1.0f - k / (float)TAIL;
        int v = (int)(peak * fade * fade);
        leds[idx] = remapColorWW(v, v, v);
    }
}

// Stars appear only at night (between the day/night switchover times)
bool isNight(const ConfigSettings &config) {
    int minutes;
    if (config.useManualTime) {
        minutes = config.testHour * 60 + config.testMinute;
    } else {
        struct tm t = {};
        if (!getLocalTime(&t, 10)) return false;
        minutes = t.tm_hour * 60 + t.tm_min;
    }
    if (calculateCurrentBrightness(minutes / 60, minutes % 60, config) <= 0.0f) return false;
    int dayStart, nightStart;
    getDayNightTimes(config, dayStart, nightStart);
    return !inWindow(minutes, dayStart, nightStart);
}

void clearStars() {
    for (Star &s : stars) s.life = 0;
}

// Twinkles the stars: each fades in and out on its own
void drawStars(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int count,
               unsigned long now, bool demo) {
    for (Star &s : stars) {
        if (s.life && now - s.start >= s.life) s.life = 0;

        // Now and then start a new star in a free slot
        if (!s.life && random(100) < (demo ? 8 : 1)) {
            s.led = random(count);
            s.start = now;
            s.life = random(1200, 3500);
            s.peak = demo ? random(60, 140)
                          : max(8, (int)(255 * config.brightnessNight * random(40, 101) / 100));
        }
        if (!s.life) continue;

        // Only draw on dark sky, one LED clear of the moon and hands
        if (leds[s.led] || clockFrame[(s.led + 1) % count] || clockFrame[(s.led + count - 1) % count]) {
            if (!demo) continue;
        }
        float wave = sinf(PI * (now - s.start) / (float)s.life);  // fade in and out
        int v = (int)(s.peak * wave * wave);
        leds[s.led] = remapColorWW(v * 4 / 5, v * 9 / 10, v);  // slightly blue white
    }
}
