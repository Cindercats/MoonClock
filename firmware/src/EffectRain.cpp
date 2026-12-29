#include "EffectParts.h"
#include "Weather.h"

// --- Rain ripple and snow warning ---
// They play at the chosen interval, within the chime hours. When snow is expected the
// snow shows instead of the rain, because it comes first in the list of effects.

static Schedule schedule;    // shared, so only one of them plays each time

static bool rightTime(const Frame &f) {
    // offset by 2 minutes so it doesn't usually land on the hourly chime
    int every = max(1, f.config.rainEveryMinutes);
    bool rightMinute = (f.when.local.tm_hour * 60 + f.when.local.tm_min) % every == 2 % every;
    return schedule.due(f.when, rightMinute, f.config.chimeFromHour, f.config.chimeToHour);
}

static bool snowDue(const Frame &f) {
    return (f.config.effectFlags & EFFECT_SNOW) && snowChance() >= f.config.snowThreshold && rightTime(f);
}

static bool rainDue(const Frame &f) {
    return (f.config.effectFlags & EFFECT_RAIN) && rainChance() >= f.config.rainThreshold && rightTime(f);
}

static void start(const Frame &f, Play &play) {
    play.length = f.config.rainSeconds * 1000UL;
    if (!play.test) schedule.played(f.when);
}

// The brightest colour level, from the one the effect was designed with
static int peak(int designed, float brightness) { return min(255, (int)lroundf(designed * brightness * 2)); }

// Blue waves running down both sides from the top, over the clock
static bool drawRain(const Frame &f, const Play &play) {
    f.startFromClock();
    const int brightest = peak(130, f.config.rainBrightness);
    for (int i = 0; i < f.count; i++) {
        int fromTop = abs(i - f.count / 2);
        float wave = sinf(fromTop * 0.25f - play.age(f) * 0.008f);
        if (wave <= 0) continue;
        int v = (int)(brightest * wave * wave * wave);
        f.leds[i] += remapColorWW(0, v / 5, v);
    }
    return true;
}

// Snowflakes drifting down both sides from the top, over the clock: small white-blue
// lights that fall slowly and twinkle, with a faint tail. They fade in and out.
static bool drawSnow(const Frame &f, const Play &play) {
    f.startFromClock();
    const int half = f.count / 2;
    const int brightest = peak(110, f.config.snowBrightness);
    unsigned long age = play.age(f);
    float seconds = age / 1000.0f;
    float envelope = 1.0f;
    if (age < 1500) envelope = age / 1500.0f;
    else if (play.length - age < 1500) envelope = (play.length - age) / 1500.0f;
    for (int k = 0; k < 28; k++) {
        uint32_t h = (uint32_t)(k + 1) * 2654435761u;
        float start = (float)((h >> 8) % (uint32_t)half);
        float speed = 4.0f + ((h >> 4) & 7) * 0.8f;          // 4 to 9.6 LEDs a second
        float place = fmodf(start + seconds * speed, (float)half);
        int side = (k & 1) ? 1 : -1;
        float twinkle = 0.65f + 0.35f * sinf(seconds * 4.0f + k * 1.7f);
        for (int tail = 0; tail < 3; tail++) {              // the flake and a short fading tail above it
            int fromTop = (int)place - tail;
            if (fromTop < 0) break;
            int i = half + side * fromTop;
            if (i < 0 || i >= f.count) continue;
            int v = (int)(brightest * envelope * twinkle) >> (tail * 2);
            f.leds[i] += remapColorWW(v * 9 / 10, v, v * 12 / 10 > 255 ? 255 : v * 12 / 10);
        }
    }
    return true;
}

const Effect snowEffect = { "snow", ROLE_SHOW, snowDue, start, drawSnow, nullptr };
const Effect rainEffect = { "rain", ROLE_SHOW, rainDue, start, drawRain, nullptr };
