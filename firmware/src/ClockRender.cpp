#include <time.h>
#include <math.h>
#include "ClockParts.h"
#include "Effects.h"

// CHANGED: replaced the long, contradictory colour-order notes
// Swap channels to suit the strip's colour order (FastLED is set to RGB)
CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b) {
    return CRGB(g, r, b);
}

// CHANGED: new function, fades the strip from what it shows now to a new frame
// CHANGED: shows a clock frame with any effect (glow, stars...) drawn on top
static void showWithEffects(const CRGB *base) {
    if (!updateEffects(leds, base, config, true)) {
        memcpy(leds, base, NUM_LEDS * sizeof(CRGB));
        FastLED.show();
    }
}

// CHANGED: fades the clock from what it shows now to a new frame. It works on
// the clock alone and puts the effects back on top of every step, so a glow or
// shimmer no longer disappears while the minute changes
static void fadeTo(const CRGB *target, int durationMs) {
    static CRGB from[NUM_LEDS], mid[NUM_LEDS];
    memcpy(from, clockFrame, sizeof(from));
    const int STEPS = 10;
    for (int step = 1; step < STEPS; step++) {
        for (int i = 0; i < NUM_LEDS; i++) {
            mid[i] = blend(from[i], target[i], step * 255 / STEPS);
        }
        showWithEffects(mid);
        delay(durationMs / STEPS);
    }
    memcpy(clockFrame, target, sizeof(from));
    showWithEffects(clockFrame);
}

// CHANGED: returns true/false so the loop knows whether to retry
// Returns false if it needs the real time and NTP hasn't synced yet
bool renderMoonClock() {
    // CHANGED: read the real time, and skip drawing if it is needed but not synced
    struct tm timeInfo = {};
    bool synced = getLocalTime(&timeInfo, 10);

    if (!synced && (!config.useManualTime || !config.useManualMoonPhase)) {
        return false;
    }

    // CHANGED: real time replaces the fixed 12:00; manual time still overrides
    int displayHour = config.useManualTime ? config.testHour : timeInfo.tm_hour;
    int displayMinute = config.useManualTime ? config.testMinute : timeInfo.tm_min;

    // CHANGED: calculated phase unless manual phase is on
    float moonPhase = config.useManualMoonPhase ? config.moonPhase
                                                : calculateMoonPhase(time(nullptr));

    ConfigSettings renderCfg = config;
    renderCfg.clockEnabled = config.displayTime;

    float br = calculateCurrentBrightness(displayHour, displayMinute, config);

    // CHANGED: sweep if time has moved on by one minute, otherwise just fade
    static int lastShown = -1;  // minutes after midnight
    int total = displayHour * 60 + displayMinute;
    bool sweep = lastShown >= 0 && (total - lastShown + 1440) % 1440 == 1;
    int frames = sweep ? 8 : 1;

    static CRGB target[NUM_LEDS];
    memcpy(target, clockFrame, sizeof(target));
    for (int f = 1; f <= frames; f++) {
        float t = sweep ? lastShown + (float)f / frames : total;
        generateLEDStripBuffer(((int)t / 60) % 24, fmod(t, 60.0f), moonPhase,
                               ledBuffer, min(config.ledCount, NUM_LEDS), renderCfg);
        for (int i = 0; i < config.ledCount && i < NUM_LEDS; i++) {
            CRGB c = remapColorWW(ledBuffer[i].r, ledBuffer[i].g, ledBuffer[i].b);
            target[i] = CRGB(c.r * br, c.g * br, c.b * br);
        }
        fadeTo(target, sweep ? 160 : 600);  // milliseconds per frame
    }
    memcpy(clockFrame, target, sizeof(clockFrame));  // CHANGED: remember for effects
    lastShown = total;
    // CHANGED: report that the clock was drawn
    return true;
}
