#include "EffectParts.h"

// The pagan days: the eight festivals of the Wheel of the Year, blood moons, blue moons
// and supermoons. Which day it is comes from Pagan.cpp. Each has its own picture, drawn
// gently over the clock for 25 seconds at a time, leaving the hands visible.

static int paganKind = PAGAN_SAMHAIN;
static unsigned long paganMs = 25000;
const unsigned long PAGAN_SHOW_MS = 25000;
const unsigned long PAGAN_TEST_MS = 15000;

// Starts at 10, 25, 40 and 55 minutes past the hour (the other celebrations use 5, 20, 35
// and 50). The festivals play within the chime hours; a moon event plays from dusk to
// dawn on the night nearest to it (see paganNow).
void checkPagan(const ConfigSettings &config, unsigned long now) {
    static int lastSlot = -1;
    struct tm t = {};
    if (showActive() || !(config.effectFlags & EFFECT_PAGAN) || config.useManualTime || !getLocalTime(&t, 10)) return;
    if (t.tm_min % 15 != 10) return;
    int slot = t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min;
    if (slot == lastSlot) return;

    int kind = paganNow(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour * 60 + t.tm_min, config.tzOffsetMinutes,
                        isNight(config), inHoursInclusive(t.tm_hour, config.chimeFromHour, config.chimeToHour));
    if (kind < 0) return;
    if (calculateCurrentBrightness(t.tm_hour, t.tm_min, config) <= 0.0f) return;
    lastSlot = slot;
    paganKind = kind;
    paganMs = PAGAN_SHOW_MS;
    startShow(EFFECT_PAGAN, now, paganMs, "#000000");
}

void startPaganTest(int kind, unsigned long now) {
    paganKind = constrain(kind, 0, PAGAN_KIND_COUNT - 1);
    paganMs = PAGAN_TEST_MS;
    startShow(EFFECT_PAGAN, now, paganMs, "#000000");
}

// A steady scatter of numbers 0-99 that changes with its two inputs, for sparks
static int noise(int a, int b) {
    unsigned int x = ((unsigned int)a * 73856093u) ^ ((unsigned int)b * 19349663u);
    x ^= x >> 13; x *= 0x5bd1e995; x ^= x >> 15;
    return (int)(x % 100);
}

static CRGB rgb(float r, float g, float b, float k) {
    auto c = [k](float v) { v *= k; return (int)(v < 0 ? 0 : v > 255 ? 255 : v); };
    return remapColorWW(c(r), c(g), c(b));
}

// The colour of one LED. h: 0 at the bottom of the ring, 1 at the top. t: seconds into the show.
static CRGB paganColour(int kind, int i, int count, float h, float t, unsigned long age, unsigned long ms, float k) {
    switch (kind) {
        case PAGAN_SAMHAIN: {  // embers and purple dusk: the veil is thin
            float v = 0.5f + 0.5f * sinf(i * 1.7f + t * 5) * sinf(i * 0.9f - t * 3);
            if (v < 0) v = 0;
            if (noise(i, age / 120) < 5) return rgb(230, 110, 20, k);
            return rgb(150 * v, 45 * v, 70 * (1 - v) + 12, k);
        }
        case PAGAN_YULE: {  // the returning light climbs from the bottom through the dark evergreen
            float rise = 0.1f + 0.9f * fminf(1.0f, t / (ms / 1000.0f * 0.6f));
            if (noise(i, age / 150) < 4) return rgb(230, 220, 170, k);
            if (h <= rise) return rgb(175, 115, 10, k * (0.45f + 0.55f * (1 - h / (rise + 0.01f))));
            return rgb(0, 38, 12, k);
        }
        case PAGAN_IMBOLC: {  // candle flames in the first thaw
            int spacing = count / 6;
            int offset = i % spacing, k6 = i / spacing;
            int distance = abs(offset - spacing / 2);
            float flicker = 0.65f + 0.35f * sinf(t * 7 + k6 * 2.3f) * sinf(t * 3.1f + k6);
            if (distance == 0) return rgb(210, 150, 70, k * flicker);
            if (distance == 1) return rgb(120, 80, 35, k * flicker);
            return rgb(6, 14, 42, k);
        }
        case PAGAN_OSTARA: {  // blossom pastels, spring and its balance of light and dark
            static const float pastel[3][3] = { {110, 165, 60}, {170, 85, 115}, {175, 155, 50} };
            int idx = ((i / 5) + (int)(t * 1.5f)) % 3;
            float glow = 0.55f + 0.45f * sinf(t * 2 + i * 0.3f);
            return rgb(pastel[idx][0], pastel[idx][1], pastel[idx][2], k * glow);
        }
        case PAGAN_BELTANE: {  // the bonfire, with the odd green spark of May
            float flameHeight = 0.4f + 0.2f * sinf(t * 3 + i * 0.4f) + 0.1f * sinf(t * 7.3f - i * 0.9f);
            if (h < flameHeight) {
                float x = 1.0f - h / flameHeight;
                return rgb(215 * powf(x, 0.6f), 95 * powf(x, 1.5f), 4 * x, k);
            }
            if (noise(i, age / 130) < 3) return rgb(20, 150, 35, k);
            return rgb(14, 0, 0, k);
        }
        case PAGAN_LITHA: {  // the sun at its height, strongest at the top
            float p = h;  // 0 at the bottom, 1 at the top
            float pulse = 0.88f + 0.12f * sinf(t * 2);
            if (p > 0.93f) return rgb(235, 205, 105, k * pulse);
            return rgb(215, 150, 10, k * pulse * (0.25f + 0.75f * p * p));
        }
        case PAGAN_LUGHNASADH: {  // first harvest: waves of ripe wheat
            float w = 0.5f + 0.5f * sinf(i * 0.16f - t * 1.3f);
            return rgb(20 + 140 * w, 50 + 55 * w, 0, k);
        }
        case PAGAN_MABON: {  // autumn balance: amber leaves above, dusk below
            float shimmer = 0.6f + 0.4f * sinf(i * 0.5f + t * 2);
            if (h > 0.5f) {
                if (noise(i, age / 140) < 5) return rgb(230, 100, 10, k);
                return rgb(170, 70, 0, k * shimmer);
            }
            return rgb(50, 20, 125, k * shimmer);
        }
        case PAGAN_BLOOD: {  // the Earth's shadow moves across a deep red moon
            float level = 0.7f + 0.25f * sinf(t * 1.2f);
            int shadowAt = (int)(count * (float)age / ms) % count;
            int d = abs(i - shadowAt);
            d = d < count - d ? d : count - d;
            if (d < count / 5) level *= 0.15f + 0.85f * d / (count / 5.0f);
            return rgb(150, 8, 0, k * level);
        }
        case PAGAN_BLUE: {  // a rare silver-blue moon, shimmering
            float ripple = 0.7f + 0.3f * sinf(i * 0.25f + t * 2) * sinf(i * 0.11f - t * 1.3f);
            if (noise(i, age / 110) < 3) return rgb(200, 220, 255, k);
            return rgb(50, 85, 190, k * ripple);
        }
        case PAGAN_SUPER:
        default: {  // a great bright moon that swells and fills the top of the ring
            float width = count * (0.1f + 0.5f * fminf(1.0f, t / (ms / 1000.0f * 0.5f)));
            float d = fabsf(i - count / 2.0f);
            if (d < width / 2) {
                float soft = 1.0f - d / (width / 2);
                return rgb(205, 205, 230, k * powf(soft, 0.7f));
            }
            return rgb(8, 8, 22, k);
        }
    }
}

void drawPagan(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int count,
               unsigned long now, unsigned long age) {
    (void)now;
    int hourLED = -10, minuteLED = -10;
    struct tm t = {};
    bool haveTime = getLocalTime(&t, 10);
    if (config.displayTime && haveTime) mapTimeToLEDIndices(t.tm_hour, t.tm_min, count, hourLED, minuteLED);
    float k = haveTime ? fmaxf(0.3f, calculateCurrentBrightness(t.tm_hour, t.tm_min, config)) : 1.0f;

    // ease in and out, so the effect never switches on or off suddenly
    float edge = fminf(age, paganMs - fminf(age, paganMs)) / 2500.0f;
    uint8_t blendAmount = (uint8_t)(255 * (edge > 1.0f ? 1.0f : edge));

    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    float seconds = age / 1000.0f;
    for (int i = 0; i < count; i++) {
        if (nearHand(i, count, hourLED, minuteLED)) continue;
        float h = min(i, count - i) / (count / 2.0f);
        CRGB c = paganColour(paganKind, i, count, h, seconds, age, paganMs, k);
        leds[i] = blend(clockFrame[i], c, blendAmount);
    }
}
