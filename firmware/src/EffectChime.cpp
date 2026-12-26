#include "EffectParts.h"

// --- Hourly chime settings ---
const unsigned long LAP_MS = 2000;        // time for the comet to lap the ring
const unsigned long PULSE_MS = 900;       // length of each hour pulse
const int COMET_TAIL = 30;

static unsigned long chimeStart = 0;
static int chimePulses = 0;               // 0 = not chiming

void startChime(int hour, unsigned long now) {
    chimeStart = now;
    chimePulses = (hour % 12 == 0) ? 12 : hour % 12;
}

void stopChime() { chimePulses = 0; }
bool chimeActive() { return chimePulses != 0; }

// Starts a chime just after each new hour, within the chosen hours
void checkChime(const ConfigSettings &config, unsigned long now) {
    static long lastChime = -1;
    struct tm t = {};
    if (!(config.effectFlags & EFFECT_CHIME) || config.useManualTime || !getLocalTime(&t, 10)) return;
    // wait 3 seconds so the hands finish moving first
    if (t.tm_min != 0 || t.tm_sec < 3 || minuteStamp(t) == lastChime) return;
    lastChime = minuteStamp(t);
    int from = config.chimeFromHour, to = config.chimeToHour, h = t.tm_hour;
    if (inHoursInclusive(h, from, to) && calculateCurrentBrightness(h, 0, config) > 0.0f) startChime(h, now);
}

// Draws one frame: a comet lap, then one pulse for each hour
void drawChime(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, unsigned long now) {
    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    int count = constrain(config.ledCount, MIN_LED_COUNT, NUM_LEDS);
    unsigned long age = now - chimeStart;

    if (age < LAP_MS) {
        int head = (int)(age * (count + COMET_TAIL) / LAP_MS);
        for (int k = 0; k < COMET_TAIL; k++) {
            int pos = head - k;
            if (pos < 0 || pos >= count) continue;
            float fade = 1.0f - k / (float)COMET_TAIL;
            int v = (int)(200 * fade * fade);
            leds[(count / 2 + pos) % count] = remapColorWW(v, v * 3 / 4, v / 3);  // starts at the top
        }
    } else if (age < LAP_MS + chimePulses * PULSE_MS) {
        float wave = sinf(PI * ((age - LAP_MS) % PULSE_MS) / (float)PULSE_MS);
        int v = (int)(60 * wave * wave);
        for (int i = 0; i < count; i++) leds[i] += remapColorWW(v, v * 3 / 4, v / 3);
    } else {
        chimePulses = 0;  // finished, leaving the plain clock
    }
    FastLED.show();
}
