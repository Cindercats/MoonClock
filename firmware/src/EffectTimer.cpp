#include "EffectParts.h"

// --- Countdown timer ---
const unsigned long FLASH_MS = 10000;          // how long to flash at the end
static long timerRequest = -1;        // seconds asked for, -1 = nothing new
static unsigned long countdownStart = 0;
static unsigned long timerMs = 0;     // 0 = no timer
static unsigned long flashMs = FLASH_MS;

void setTimer(long seconds) { timerRequest = seconds; }

long timerRemaining() {
    if (timerRequest >= 0) return timerRequest;  // about to start, or about to be cancelled
    unsigned long age = millis() - countdownStart;
    return (timerMs && age < timerMs) ? (timerMs - age + 999) / 1000 : 0;
}

bool timerActive() { return timerMs != 0 || timerRequest > 0; }
bool timerRunning() { return timerMs != 0; }

// A test is a 12 second timer with a short flash, and never replaces a real one
void startTimerTest(unsigned long now) {
    if (!timerActive()) {
        countdownStart = now;
        flashMs = 3000;
        timerMs = 12000;
    }
}

// Starts (or cancels, with 0) a timer the web page asked for
void applyTimerRequest(unsigned long now) {
    if (timerRequest >= 0) {
        countdownStart = now;
        flashMs = FLASH_MS;
        timerMs = timerRequest * 1000UL;
        timerRequest = -1;
    }
}

// The ring empties clockwise from the top: green, then amber, then red
void drawTimer(CRGB *leds, int count, unsigned long now) {
    unsigned long age = now - countdownStart;
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    if (age < timerMs) {
        float left = 1.0f - age / (float)timerMs;
        int lit = (int)ceilf(left * count);
        CRGB colour = left > 0.5f ? remapColorWW(0, 90, 0)
                    : left > 0.2f ? remapColorWW(100, 60, 0)
                    : remapColorWW(100, 0, 0);
        for (int p = count - lit; p < count; p++) leds[(count / 2 + p) % count] = colour;
    } else if (age < timerMs + flashMs) {
        if (((age - timerMs) / 500) % 2 == 0) {
            for (int i = 0; i < count; i++) leds[i] = remapColorWW(120, 0, 0);
        }
    } else {
        timerMs = 0;  // finished
    }
    FastLED.show();
}
