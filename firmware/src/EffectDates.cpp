#include "EffectParts.h"

// --- Your own special dates, and Christmas ---
// They play at 5, 20, 35 and 50 minutes past the hour, within the chime hours.
const unsigned long DATE_MS = 20000;
const unsigned long DATE_TEST_MS = 10000;

static Schedule schedule;    // shared, as only one of them plays on any day
static CRGB colour;

// Your own date for today, or nullptr
static const SpecialDate *todaysDate(const Frame &f) {
    const struct tm &t = f.when.local;
    for (const SpecialDate &d : f.config.specialDates) {
        if (specialDateMatches(d, t.tm_mon + 1, t.tm_mday, t.tm_year + 1900)) return &d;
    }
    return nullptr;
}

static bool rightTime(const Frame &f) {
    return (f.config.effectFlags & EFFECT_DATES) && !isBirthdayTime(f) &&
           schedule.due(f.when, f.when.local.tm_min % 15 == 5, f.config.chimeFromHour, f.config.chimeToHour);
}

static bool dateDue(const Frame &f) { return rightTime(f) && todaysDate(f); }

// 24 to 26 December, unless you have a date of your own that day
static bool christmasDue(const Frame &f) {
    const struct tm &t = f.when.local;
    return t.tm_mon == 11 && t.tm_mday >= 24 && t.tm_mday <= 26 && rightTime(f) && !todaysDate(f);
}

static void start(const Frame &f, Play &play) {
    play.length = play.test ? DATE_TEST_MS : DATE_MS;
    if (!play.test) schedule.played(f.when);
}

static void startDate(const Frame &f, Play &play) {
    start(f, play);
    const SpecialDate *date = play.test ? nullptr : todaysDate(f);
    if (play.test) {  // a test uses the first date you have saved
        for (const SpecialDate &d : f.config.specialDates) {
            if (d.month) { date = &d; break; }
        }
    }
    RGBColor c = hexToRgb(date ? date->colour : "#FF00FF");
    colour = remapColorWW(c.r / 2, c.g / 2, c.b / 2);
}

// Rotating blocks of two colours, leaving the hands visible
static bool drawBlocks(const Frame &f, CRGB one, CRGB other) {
    f.startFromClock();
    for (int i = 0; i < f.count; i++) {
        if (f.onHand(i)) continue;
        f.leds[i] = ((i + f.now / 150) / 6) % 2 == 0 ? one : other;
    }
    return true;
}

static bool drawDate(const Frame &f, const Play &) { return drawBlocks(f, colour, remapColorWW(30, 30, 30)); }
static bool drawChristmas(const Frame &f, const Play &) {
    return drawBlocks(f, remapColorWW(100, 0, 0), remapColorWW(0, 100, 0));
}

const Effect datesEffect = { "dates", ROLE_SHOW, dateDue, startDate, drawDate, nullptr };
const Effect christmasEffect = { "xmas", ROLE_SHOW, christmasDue, start, drawChristmas, nullptr };
