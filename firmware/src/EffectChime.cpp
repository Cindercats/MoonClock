#include "EffectParts.h"

// --- Hourly chime settings ---
const unsigned long LAP_MS = 2000;        // time for the comet to lap the ring
const unsigned long PULSE_MS = 900;       // length of each hour pulse
const int COMET_TAIL = 30;                // LEDs on the design ring (Ring.h)

static unsigned long chimeStart = 0;
static int chimePulses = 0;               // 0 = not chiming

void startChime(int hour, unsigned long now) {
    chimeStart = now;
    chimePulses = (hour % 12 == 0) ? 12 : hour % 12;
}

void stopChime() { chimePulses = 0; }
bool chimeActive() { return chimePulses != 0; }

// Starts a chime just after each new hour, within the chosen hours
void checkChime(const Frame &f) {
    static Schedule schedule;
    const struct tm &t = f.when.local;
    // wait 3 seconds so the hands finish moving first
    bool onTheHour = t.tm_min == 0 && t.tm_sec >= 3;
    if (!(f.config.effectFlags & EFFECT_CHIME)) return;
    if (!schedule.due(f.when, onTheHour, f.config.chimeFromHour, f.config.chimeToHour)) return;
    schedule.played(f.when);
    startChime(t.tm_hour, f.now);
}

// Draws one frame: a comet lap, then one pulse for each hour
void drawChime(const Frame &f) {
    f.startFromClock();
    const int tail = ringLength(COMET_TAIL, f.count);
    unsigned long age = f.now - chimeStart;

    if (age < LAP_MS) {
        int head = (int)(age * (f.count + tail) / LAP_MS);
        for (int k = 0; k < tail; k++) {
            int pos = head - k;
            if (pos < 0 || pos >= f.count) continue;
            float fade = 1.0f - k / (float)tail;
            int v = (int)(200 * fade * fade);
            f.leds[(f.count / 2 + pos) % f.count] = remapColorWW(v, v * 3 / 4, v / 3);  // starts at the top
        }
    } else if (age < LAP_MS + chimePulses * PULSE_MS) {
        float wave = sinf(PI * ((age - LAP_MS) % PULSE_MS) / (float)PULSE_MS);
        int v = (int)(60 * wave * wave);
        for (int i = 0; i < f.count; i++) f.leds[i] += remapColorWW(v, v * 3 / 4, v / 3);
    } else {
        chimePulses = 0;  // finished, leaving the plain clock
    }
    FastLED.show();
}
