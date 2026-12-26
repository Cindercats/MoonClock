#include "EffectParts.h"

// --- Sunrise and sunset glow settings ---
const long GLOW_HALF_SECONDS = 300;       // 5 minutes either side of dawn and dusk
const int GLOW_PEAK = 110;                // strongest colour level (0-255)

// Returns 0-1 for how strong the glow is now, and whether it is the dusk one
float glowLevel(const ConfigSettings &config, bool &dusk) {
    struct tm t = {};
    if (config.useManualTime || !getLocalTime(&t, 10)) return 0;
    if (calculateCurrentBrightness(t.tm_hour, t.tm_min, config) <= 0.0f) return 0;
    int dayStart, nightStart;
    getDayNightTimes(config, dayStart, nightStart);
    int length = abs(nightStart - dayStart);
    if (length == 0 || length >= 1440) return 0;  // no dawn or dusk today

    long now = t.tm_hour * 3600L + t.tm_min * 60L + t.tm_sec;
    const int times[2] = { dayStart, nightStart };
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

// Adds a warm wash that rises from the bottom of the ring
void drawGlow(CRGB *leds, int count, float level, bool dusk) {
    for (int i = 0; i < count; i++) {
        float height = min(i, count - i) / (count / 2.0f);  // 0 = bottom, 1 = top
        float amount = 1.0f - height / (0.3f + 0.9f * level);
        if (amount <= 0) continue;
        int v = (int)(GLOW_PEAK * level * amount);
        // dawn is golden pink, dusk is deeper orange red
        leds[i] += dusk ? remapColorWW(v, v * 3 / 10, 0) : remapColorWW(v, v / 2, v / 4);
    }
}
