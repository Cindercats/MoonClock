#include "EffectParts.h"

// --- Countdown timer ---
const unsigned long FLASH_MS = 10000;          // how long to flash at the end
static long timerRequest = -1;        // seconds asked for, 0 = cancel, -1 = nothing new
static unsigned long countdownStart = 0;
static unsigned long timerMs = 0;     // 0 = no timer

void setTimer(long seconds) { timerRequest = seconds; }

long timerRemaining() {
    if (timerRequest >= 0) return timerRequest;  // about to start, or about to be cancelled
    unsigned long age = millis() - countdownStart;
    return (timerMs && age < timerMs) ? (timerMs - age + 999) / 1000 : 0;
}

bool timerWaiting() { return timerRequest > 0; }

static bool due(const Frame &) { return timerWaiting(); }

// A test is a 12 second timer with a short flash
static void start(const Frame &f, Play &play) {
    countdownStart = f.now;
    timerMs = play.test ? 12000 : timerRequest * 1000UL;
    play.length = timerMs + (play.test ? 3000 : FLASH_MS);
    timerRequest = -1;
}

static void stop() { timerMs = 0; }

// The ring empties clockwise from the top: green, then amber, then red
static bool draw(const Frame &f, const Play &play) {
    if (timerRequest == 0) return false;  // cancelled
    unsigned long age = play.age(f);
    fill_solid(f.leds, NUM_LEDS, CRGB::Black);
    if (age < timerMs) {
        float left = 1.0f - age / (float)timerMs;
        int lit = (int)ceilf(left * f.count);
        CRGB colour = left > 0.5f ? remapColorWW(0, 90, 0)
                    : left > 0.2f ? remapColorWW(100, 60, 0)
                    : remapColorWW(100, 0, 0);
        for (int p = f.count - lit; p < f.count; p++) f.leds[(f.count / 2 + p) % f.count] = colour;
    } else if (((age - timerMs) / 500) % 2 == 0) {  // flash
        for (int i = 0; i < f.count; i++) f.leds[i] = remapColorWW(120, 0, 0);
    }
    return true;
}

const Effect timerEffect = { "timer", ROLE_URGENT, due, start, draw, stop };
