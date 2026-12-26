#include "EffectParts.h"

// Both appear only at night, and not if the night brightness is zero
static bool starryNight(const Frame &f) { return f.night && f.config.brightnessNight > 0; }

// --- Twinkling stars ---
const int MAX_STARS = 8;                  // most stars visible at once

struct Star { int led; unsigned long start; unsigned long life; int peak; };
static Star stars[MAX_STARS];             // life == 0 means the slot is free

static bool starsDue(const Frame &f) { return (f.config.effectFlags & EFFECT_STARS) && starryNight(f); }

static void stopStars() {
    for (Star &s : stars) s.life = 0;
}

// Twinkles the stars: each fades in and out on its own
static bool drawStars(const Frame &f, const Play &play) {
    if (play.test) fill_solid(f.leds, NUM_LEDS, CRGB::Black);  // so they can be seen at any time
    for (Star &s : stars) {
        if (s.life && f.now - s.start >= s.life) s.life = 0;

        // Now and then start a new star in a free slot
        if (!s.life && random(100) < (play.test ? 8 : 1)) {
            s.led = random(f.count);
            s.start = f.now;
            s.life = random(1200, 3500);
            s.peak = play.test ? random(60, 140)
                          : max(8, (int)(255 * f.config.brightnessNight * random(40, 101) / 100));
        }
        if (!s.life) continue;

        // Only draw on dark sky, one LED clear of the moon and hands
        if (f.leds[s.led] || f.clock[(s.led + 1) % f.count] || f.clock[(s.led + f.count - 1) % f.count]) {
            if (!play.test) continue;
        }
        float wave = sinf(PI * (f.now - s.start) / (float)s.life);  // fade in and out
        int v = (int)(s.peak * wave * wave);
        f.leds[s.led] = remapColorWW(v * 4 / 5, v * 9 / 10, v);  // slightly blue white
    }
    return true;
}

const Effect starsEffect = { "stars", ROLE_LAYER, starsDue, nullptr, drawStars, stopStars };

// --- Shooting stars ---
// Chosen on the design ring, and scaled to suit others (Ring.h)
const float SPEED = 0.07f;                // LEDs per millisecond
const int TAIL = 14;                      // tail length in LEDs

struct Meteor { bool active; unsigned long start; int from, dir, length; };
static Meteor meteor = { false, 0, 0, 1, 0 };
static unsigned long nextMeteor = 0;      // 0 = not decided yet
static int testMeteors = 0;               // how many a test has launched

// True within two days of the peak of a main annual meteor shower
static bool isMeteorShower(const Frame &f) {
    if (!f.when.known) return false;
    const struct tm &t = f.when.local;
    const int peaks[][2] = { {1,3}, {4,22}, {5,6}, {8,12}, {10,21}, {11,17}, {12,14}, {12,22} };
    for (auto &p : peaks) {
        if (t.tm_mon + 1 == p[0] && abs(t.tm_mday - p[1]) <= 2) return true;
    }
    return false;
}

static void launchMeteor(const Frame &f) {
    meteor = { true, f.now, (int)random(f.count), random(2) ? 1 : -1, ringLength(random(40, 75), f.count) };
}

static void startShooting(const Frame &, Play &) { testMeteors = 0; }
static void stopShooting() { meteor.active = false; }

// Decides when the next one appears, and is due while one is crossing the ring
static bool shootingDue(const Frame &f) {
    if (!(f.config.effectFlags & EFFECT_SHOOTING) || !starryNight(f)) {
        nextMeteor = 0;
        stopShooting();
        return false;
    }
    if (!nextMeteor || (long)(f.now - nextMeteor) >= 0) {
        if (nextMeteor) launchMeteor(f);
        // every 2 to 8 minutes, or 20 to 90 seconds during a shower
        nextMeteor = f.now + (isMeteorShower(f) ? random(20000, 90000) : random(120000, 480000));
    }
    return meteor.active;
}

// Draws the head and tail, passing behind the moon and hands
static bool drawShooting(const Frame &f, const Play &play) {
    if (play.test) {  // one every 3 seconds, on a dark ring so it can be seen at any time
        fill_solid(f.leds, NUM_LEDS, CRGB::Black);
        if (!meteor.active && play.age(f) >= testMeteors * 3000UL) {
            launchMeteor(f);
            testMeteors++;
        }
        if (!meteor.active) return true;
    }
    const int tail = ringLength(TAIL, f.count);
    const int peak = play.test ? 220 : constrain((int)(400 * f.config.brightnessNight), 30, 255);
    float head = (f.now - meteor.start) * SPEED * ringScale(f.count);
    if (head > meteor.length + tail) { meteor.active = false; return true; }
    for (int k = 0; k < tail; k++) {
        int pos = (int)head - k;
        if (pos < 0 || pos > meteor.length) continue;
        int idx = ringIndex(meteor.from + meteor.dir * pos, f.count);
        if (!play.test && f.clock[idx]) continue;  // a test has nothing to hide behind
        float fade = 1.0f - k / (float)tail;
        int v = (int)(peak * fade * fade);
        f.leds[idx] = remapColorWW(v, v, v);
    }
    return true;
}

const Effect shootingEffect = { "shooting", ROLE_LAYER, shootingDue, startShooting, drawShooting, stopShooting };
