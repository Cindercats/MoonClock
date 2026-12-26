#include "EffectParts.h"

// --- Hourly chime settings ---
const unsigned long LAP_MS = 2000;        // time for the comet to lap the ring
const unsigned long PULSE_MS = 900;       // length of each hour pulse
const int COMET_TAIL = 30;                // LEDs on the design ring (Ring.h)

static Schedule schedule;

// Just after each new hour, within the chosen hours
static bool due(const Frame &f) {
    const struct tm &t = f.when.local;
    // wait 3 seconds so the hands finish moving first
    bool onTheHour = t.tm_min == 0 && t.tm_sec >= 3;
    return (f.config.effectFlags & EFFECT_CHIME) &&
           schedule.due(f.when, onTheHour, f.config.chimeFromHour, f.config.chimeToHour);
}

static void start(const Frame &f, Play &play) {
    int hour = f.when.local.tm_hour % 12;
    play.length = LAP_MS + (hour ? hour : 12) * PULSE_MS;
    if (!play.test) schedule.played(f.when);
}

// Draws one frame: a comet lap, then one pulse for each hour
static bool draw(const Frame &f, const Play &play) {
    f.startFromClock();
    const int tail = ringLength(COMET_TAIL, f.count);
    unsigned long age = play.age(f);

    if (age < LAP_MS) {
        int head = (int)(age * (f.count + tail) / LAP_MS);
        for (int k = 0; k < tail; k++) {
            int pos = head - k;
            if (pos < 0 || pos >= f.count) continue;
            float fade = 1.0f - k / (float)tail;
            int v = (int)(200 * fade * fade);
            f.leds[(f.count / 2 + pos) % f.count] = remapColorWW(v, v * 3 / 4, v / 3);  // starts at the top
        }
    } else {
        float wave = sinf(PI * ((age - LAP_MS) % PULSE_MS) / (float)PULSE_MS);
        int v = (int)(60 * wave * wave);
        for (int i = 0; i < f.count; i++) f.leds[i] += remapColorWW(v, v * 3 / 4, v / 3);
    }
    return true;
}

const Effect chimeEffect = { "chime", ROLE_GUEST, due, start, draw, nullptr };
