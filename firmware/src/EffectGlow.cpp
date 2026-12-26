#include "EffectParts.h"

// --- Sunrise and sunset glow settings ---
const long GLOW_HALF_SECONDS = 300;       // 5 minutes either side of dawn and dusk
const int GLOW_PEAK = 110;                // strongest colour level (0-255)

// Returns 0-1 for how strong the glow is now, and whether it is the dusk one
static float glowLevel(const Frame &f, bool &dusk) {
    if (!mayPlay(f.when, 0, 23)) return 0;
    const struct tm &t = f.when.local;
    int length = abs(f.nightStart - f.dayStart);
    if (length == 0 || length >= 1440) return 0;  // no dawn or dusk today

    long now = t.tm_hour * 3600L + t.tm_min * 60L + t.tm_sec;
    const int times[2] = { f.dayStart, f.nightStart };
    for (int i = 0; i < 2; i++) {
        long diff = now - times[i] * 60L;
        if (diff > 43200) diff -= 86400;
        if (diff < -43200) diff += 86400;
        if (labs(diff) < GLOW_HALF_SECONDS) {
            dusk = (i == 1);
            float wave = cosf(PI / 2 * diff / (float)GLOW_HALF_SECONDS);
            return wave * wave;  // swells and fades gently
        }
    }
    return 0;
}

static bool due(const Frame &f) {
    bool dusk;
    return (f.config.effectFlags & EFFECT_GLOW) && glowLevel(f, dusk) > 0;
}

// Adds a warm wash that rises from the bottom of the ring
static bool draw(const Frame &f, const Play &play) {
    bool dusk = false;
    float level;
    if (play.test) {  // the dawn glow, then the dusk glow
        const unsigned long half = LAYER_TEST_MS / 2;
        dusk = play.age(f) >= half;
        float wave = sinf(PI * (play.age(f) % half) / (float)half);
        level = wave * wave;
        if (level <= 0) return true;
    } else {
        level = glowLevel(f, dusk);
    }
    for (int i = 0; i < f.count; i++) {
        float height = min(i, f.count - i) / (f.count / 2.0f);  // 0 = bottom, 1 = top
        float amount = 1.0f - height / (0.3f + 0.9f * level);
        if (amount <= 0) continue;
        int v = (int)(GLOW_PEAK * level * amount);
        // dawn is golden pink, dusk is deeper orange red
        f.leds[i] += dusk ? remapColorWW(v, v * 3 / 10, 0) : remapColorWW(v, v / 2, v / 4);
    }
    return true;
}

const Effect glowEffect = { "glow", ROLE_LAYER, due, nullptr, draw, nullptr };
