#include "EffectParts.h"

// --- Birthday surprise (5 May) ---
// To show candles at the end, put his year of birth here, for example 2015.
// Leave it as 0 to skip the candles.
const int BIRTH_YEAR = 0;
const unsigned long RAINBOW_MS = 25000;
const unsigned long CANDLES_MS = 10000;

static int birthdayAge(int year) {
    int age = year - BIRTH_YEAR;
    return (BIRTH_YEAR > 0 && age >= 1 && age <= 40) ? age : 0;
}

// It needs no setting: it plays from 07:00 to 22:00 on 5 May
bool isBirthdayTime(const Frame &f) {
    return f.when.local.tm_mon == 4 && f.when.local.tm_mday == 5 && mayPlay(f.when, 7, 22);
}

static Schedule schedule;

static bool due(const Frame &f) {
    return isBirthdayTime(f) && schedule.due(f.when, f.when.local.tm_min % 15 == 5, 7, 22);
}

static void start(const Frame &f, Play &play) {
    if (!play.test) schedule.played(f.when);
    bool candles = f.when.known && birthdayAge(f.when.local.tm_year + 1900) > 0;
    play.length = RAINBOW_MS + (candles ? CANDLES_MS : 0);
}

// A rainbow chasing round the ring with confetti, then one candle for each year
static bool draw(const Frame &f, const Play &play) {
    const float br = f.level(0.35f);
    unsigned long age = play.age(f);
    f.startFromClock();

    for (int i = 0; i < f.count; i++) {
        if (f.onHand(i)) continue;
        if (age < RAINBOW_MS) {
            CRGB c = CHSV((uint8_t)(i * 256 / f.count + f.now / 6), 255, (uint8_t)(110 * br));
            f.leds[i] = remapColorWW(c.r, c.g, c.b);
        } else {
            f.leds[i] = CRGB::Black;  // dark sky for the candles
        }
    }
    if (age < RAINBOW_MS) {
        for (int k = 0; k < 4; k++) f.leds[random(f.count)] = remapColorWW(150, 150, 150);  // confetti
    } else {
        int candles = f.when.known ? birthdayAge(f.when.local.tm_year + 1900) : 0;
        int start = f.count / 2 - ((candles - 1) * 3) / 2;
        for (int k = 0; k < candles; k++) {
            int v = random(70, 130);
            f.leds[ringIndex(start + k * 3, f.count)] = remapColorWW(v, v * 6 / 10, 0);  // flickering flame
        }
    }
    return true;
}

const Effect birthdayEffect = { "birthday", ROLE_SHOW, due, start, draw, nullptr };
