#include <time.h>
#include <math.h>
#include "ClockParts.h"
#include "Effects.h"
#include "Ring.h"

// Swap channels to suit the strip's colour order (FastLED is set to RGB)
CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b) {
    return CRGB(g, r, b);
}

// Shows a clock frame with any effect (glow, stars...) drawn on top
static void showWithEffects(const CRGB *base) {
    if (!updateEffects(leds, base, config, true)) {
        memcpy(leds, base, NUM_LEDS * sizeof(CRGB));
        FastLED.show();
    }
}

// Fades the clock from what it shows now to a new frame. It works on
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

// Returns false if it needs the real time and it has not synced yet, so the loop tries again
bool renderMoonClock() {
    struct tm timeInfo = {};
    bool synced = getLocalTime(&timeInfo, 10);

    if (!synced && (!config.useManualTime || !config.useManualMoonPhase)) {
        return false;
    }

    int displayHour = config.useManualTime ? config.testHour : timeInfo.tm_hour;
    int displayMinute = config.useManualTime ? config.testMinute : timeInfo.tm_min;

    float moonPhase = config.useManualMoonPhase ? config.moonPhase
                                                : calculateMoonPhase(time(nullptr));

    ConfigSettings renderCfg = config;
    renderCfg.clockEnabled = config.displayTime;

    float br = calculateCurrentBrightness(displayHour, displayMinute, config);

    // Sweep if time has moved on by one minute, otherwise just fade
    static int lastShown = -1;  // minutes after midnight
    int total = displayHour * 60 + displayMinute;
    bool sweep = lastShown >= 0 && (total - lastShown + 1440) % 1440 == 1;
    int frames = sweep ? 8 : 1;

    const int count = ringSize(config);
    static CRGB target[NUM_LEDS];
    memcpy(target, clockFrame, sizeof(target));
    for (int f = 1; f <= frames; f++) {
        float t = sweep ? lastShown + (float)f / frames : total;
        generateLEDStripBuffer(((int)t / 60) % 24, fmod(t, 60.0f), moonPhase,
                               ledBuffer, count, renderCfg);
        for (int i = 0; i < count; i++) {
            CRGB c = remapColorWW(ledBuffer[i].r, ledBuffer[i].g, ledBuffer[i].b);
            target[i] = CRGB(c.r * br, c.g * br, c.b * br);
        }
        fadeTo(target, sweep ? 160 : 600);  // milliseconds per frame
    }
    memcpy(clockFrame, target, sizeof(clockFrame));  // remember for effects
    lastShown = total;
    return true;
}
