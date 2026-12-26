#include "EffectParts.h"

// --- Full moon shimmer ---
// Shows for one whole night, dusk to dawn: the night nearest to the full moon, the same
// rule as the pagan moon events. With a manual phase it shows when that is close to full.
const float MANUAL_FULL_DAYS = 1.0f;

bool isFullMoon(const ConfigSettings &config) {
    if (config.useManualMoonPhase) return fabsf(config.moonPhase - 0.5f) <= MANUAL_FULL_DAYS / 29.53f;
    time_t now = time(nullptr);
    return now >= 1577836800 && isFullMoonNight(now, config.tzOffsetMinutes);  // false until the time is known
}

// Turns the moon golden with slow ripples of light, leaving the hands alone
void drawFullMoon(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config,
                         int count, unsigned long now, bool test) {
    int hourLED = -10, minuteLED = -10;
    struct tm t = {};
    if (config.displayTime && (config.useManualTime || getLocalTime(&t, 10))) {
        mapTimeToLEDIndices(config.useManualTime ? config.testHour : t.tm_hour,
                            config.useManualTime ? config.testMinute : t.tm_min,
                            count, hourLED, minuteLED);
    }
    for (int i = 0; i < count; i++) {
        if (nearHand(i, count, hourLED, minuteLED)) continue;
        int level = max(clockFrame[i].r, max(clockFrame[i].g, clockFrame[i].b));
        if (test) level = 127;
        float ripple = 0.75f + 0.25f * sinf(i * 0.25f + now * 0.002f) * sinf(i * 0.11f - now * 0.0013f);
        int v = (int)(level * ripple);
        leds[i] = remapColorWW(v, v * 7 / 10, v / 5);  // gold
    }
}
