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

static bool due(const Frame &f) { return (f.config.effectFlags & EFFECT_FULLMOON) && f.night && f.fullMoon; }

// Turns the moon golden with slow ripples of light, leaving the hands alone
static bool draw(const Frame &f, const Play &play) {
    for (int i = 0; i < f.count; i++) {
        if (f.onHand(i)) continue;
        int level = max(f.clock[i].r, max(f.clock[i].g, f.clock[i].b));
        if (play.test) level = 127;
        float ripple = 0.75f + 0.25f * sinf(i * 0.25f + f.now * 0.002f) * sinf(i * 0.11f - f.now * 0.0013f);
        int v = (int)(level * ripple);
        f.leds[i] = remapColorWW(v, v * 7 / 10, v / 5);  // gold
    }
    return true;
}

const Effect fullMoonEffect = { "fullmoon", ROLE_LAYER, due, nullptr, draw, nullptr };
