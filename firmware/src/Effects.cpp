#include <Arduino.h>
#include <time.h>
#include <math.h>
#include "Effects.h"
#include "Weather.h"
#include "Engine.h"

extern CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b);  // in main.cpp

// --- Twinkling stars settings ---
const int MAX_STARS = 8;                  // most stars visible at once
const unsigned long DEMO_MS = 15000;      // length of the web page test
const unsigned long FRAME_MS = 30;        // time between animation frames

struct Star { int led; unsigned long start; unsigned long life; int peak; };
static Star stars[MAX_STARS];             // life == 0 means the slot is free
static volatile int demoRequested = 0;    // which effect to test

void requestDemo(int effect) { demoRequested = effect; }

// --- Shooting star settings ---
const float SPEED = 0.07f;                // LEDs per millisecond
const int TAIL = 14;                      // tail length in LEDs

struct Meteor { bool active; unsigned long start; int from, dir, length; };
static Meteor meteor = { false, 0, 0, 1, 0 };

// True within two days of the peak of a main annual meteor shower
static bool isMeteorShower() {
    struct tm t = {};
    if (!getLocalTime(&t, 10)) return false;
    const int peaks[][2] = { {1,3}, {4,22}, {5,6}, {8,12}, {10,21}, {11,17}, {12,14}, {12,22} };
    for (auto &p : peaks) {
        if (t.tm_mon + 1 == p[0] && abs(t.tm_mday - p[1]) <= 2) return true;
    }
    return false;
}

static void launchMeteor(unsigned long now, int count) {
    meteor = { true, now, (int)random(count), random(2) ? 1 : -1, (int)random(40, 75) };
}

// Draws the head and tail, passing behind the moon and hands
static void drawMeteor(CRGB *leds, const CRGB *sky, unsigned long now, int count, int peak) {
    float head = (now - meteor.start) * SPEED;
    if (head > meteor.length + TAIL) { meteor.active = false; return; }
    for (int k = 0; k < TAIL; k++) {
        int pos = (int)head - k;
        if (pos < 0 || pos > meteor.length) continue;
        int idx = ((meteor.from + meteor.dir * pos) % count + count) % count;
        if (sky && sky[idx]) continue;
        float fade = 1.0f - k / (float)TAIL;
        int v = (int)(peak * fade * fade);
        leds[idx] = remapColorWW(v, v, v);
    }
}

// Stars appear only at night (between the day/night switchover times)
static bool isNight(const ConfigSettings &config) {
    int minutes;
    if (config.useManualTime) {
        minutes = config.testHour * 60 + config.testMinute;
    } else {
        struct tm t = {};
        if (!getLocalTime(&t, 10)) return false;
        minutes = t.tm_hour * 60 + t.tm_min;
    }
    if (calculateCurrentBrightness(minutes / 60, minutes % 60, config) <= 0.0f) return false;
    int dayStart, nightStart;
    getDayNightTimes(config, dayStart, nightStart);
    bool isDay = (dayStart <= nightStart) ? (minutes >= dayStart && minutes < nightStart)
                                          : (minutes >= dayStart || minutes < nightStart);
    return !isDay;
}

// --- Hourly chime settings ---
const unsigned long LAP_MS = 2000;        // time for the comet to lap the ring
const unsigned long PULSE_MS = 900;       // length of each hour pulse
const int COMET_TAIL = 30;

static unsigned long chimeStart = 0;
static int chimePulses = 0;               // 0 = not chiming

static void startChime(int hour, unsigned long now) {
    chimeStart = now;
    chimePulses = (hour % 12 == 0) ? 12 : hour % 12;
}

// Starts a chime just after each new hour, within the chosen hours
static void checkChime(const ConfigSettings &config, unsigned long now) {
    static int lastHour = -1;
    struct tm t = {};
    if (!(config.effectFlags & EFFECT_CHIME) || config.useManualTime || !getLocalTime(&t, 10)) return;
    // wait 3 seconds so the hands finish moving first
    if (t.tm_min != 0 || t.tm_sec < 3 || t.tm_hour == lastHour) return;
    lastHour = t.tm_hour;
    int from = config.chimeFromHour, to = config.chimeToHour, h = t.tm_hour;
    bool inHours = (from <= to) ? (h >= from && h <= to) : (h >= from || h <= to);
    if (inHours && calculateCurrentBrightness(h, 0, config) > 0.0f) startChime(h, now);
}

// Draws one frame: a comet lap, then one pulse for each hour
static void drawChime(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, unsigned long now) {
    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    int count = constrain(config.ledCount, 3, NUM_LEDS);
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

// --- Sunrise and sunset glow settings ---
const long GLOW_HALF_SECONDS = 300;       // 5 minutes either side of dawn and dusk
const int GLOW_PEAK = 110;                // strongest colour level (0-255)

// Returns 0-1 for how strong the glow is now, and whether it is the dusk one
static float glowLevel(const ConfigSettings &config, bool &dusk) {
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
static void drawGlow(CRGB *leds, int count, float level, bool dusk) {
    for (int i = 0; i < count; i++) {
        float height = min(i, count - i) / (count / 2.0f);  // 0 = bottom, 1 = top
        float amount = 1.0f - height / (0.3f + 0.9f * level);
        if (amount <= 0) continue;
        int v = (int)(GLOW_PEAK * level * amount);
        // dawn is golden pink, dusk is deeper orange red
        leds[i] += dusk ? remapColorWW(v, v * 3 / 10, 0) : remapColorWW(v, v / 2, v / 4);
    }
}

// --- Full moon shimmer ---
extern float calculateMoonPhase(time_t now);  // in main.cpp
extern void mapTimeToLEDIndices(int hour, float minute, int ledCount,
                                int &hourLED, int &minuteLED);  // in Engine.cpp
const float FULL_MOON_DAYS = 1.0f;        // how close to full counts, either side

static bool isFullMoon(const ConfigSettings &config) {
    time_t now = time(nullptr);
    if (!config.useManualMoonPhase && now < 1577836800) return false;  // no time yet
    float phase = config.useManualMoonPhase ? config.moonPhase : calculateMoonPhase(now);
    return fabsf(phase - 0.5f) <= FULL_MOON_DAYS / 29.53f;
}

// Turns the moon golden with slow ripples of light, leaving the hands alone
static void drawFullMoon(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config,
                         int count, unsigned long now, bool test) {
    int hourLED = -10, minuteLED = -10;
    struct tm t = {};
    if (config.displayTime && (config.useManualTime || getLocalTime(&t, 10))) {
        mapTimeToLEDIndices(config.useManualTime ? config.testHour : t.tm_hour,
                            config.useManualTime ? config.testMinute : t.tm_min,
                            count, hourLED, minuteLED);
    }
    for (int i = 0; i < count; i++) {
        int toHour = abs(i - hourLED), toMinute = abs(i - minuteLED);
        if (hourLED >= 0 && (min(toHour, count - toHour) <= 2 || min(toMinute, count - toMinute) <= 1)) continue;
        int level = max(clockFrame[i].r, max(clockFrame[i].g, clockFrame[i].b));
        if (test) level = 127;
        float ripple = 0.75f + 0.25f * sinf(i * 0.25f + now * 0.002f) * sinf(i * 0.11f - now * 0.0013f);
        int v = (int)(level * ripple);
        leds[i] = remapColorWW(v, v * 7 / 10, v / 5);  // gold
    }
}

extern CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b);
extern void mapTimeToLEDIndices(int hour, float minute, int ledCount,
                                int &hourLED, int &minuteLED);

// --- Countdown timer ---
const unsigned long FLASH_MS = 10000;          // how long to flash at the end
static volatile long timerRequest = -1;        // seconds asked for, -1 = nothing new
static volatile unsigned long countdownStart = 0;
static volatile unsigned long timerMs = 0;     // 0 = no timer
static unsigned long flashMs = FLASH_MS;

void setTimer(long seconds) { timerRequest = seconds; }

long timerRemaining() {
    if (timerRequest > 0) return timerRequest;
    unsigned long age = millis() - countdownStart;
    return (timerMs && age < timerMs) ? (timerMs - age + 999) / 1000 : 0;
}

static bool timerActive() { return timerMs != 0 || timerRequest > 0; }

// --- Special dates ---
const unsigned long SHOW_MS = 20000;       // length of a date celebration
const unsigned long COUNTDOWN_MS = 10000;  // New Year countdown
const unsigned long FIREWORKS_MS = 60000;  // fireworks after midnight

static int activeShow = 0;   // 0, EFFECT_DATES, EFFECT_XMAS or EFFECT_NEWYEAR
static unsigned long showStart = 0, showMs = 0;
static CRGB showColour;

bool ringBusy() { return timerActive() || activeShow != 0; }

static void startShow(int type, unsigned long start, unsigned long length, const char *hex) {
    activeShow = type;
    showStart = start;
    showMs = length;
    RGBColor c = hexToRgb(hex);
    showColour = remapColorWW(c.r / 2, c.g / 2, c.b / 2);
}

// New Year starts at 23:59:50. Other dates play at 5, 20, 35 and 50 minutes
// past each hour, within the chime hours
static unsigned long birthdayLength();  // defined further down

static void checkDates(const ConfigSettings &config, unsigned long now) {
    static int lastSlot = -1;
    struct tm t = {};
    if (activeShow || config.useManualTime || !getLocalTime(&t, 10)) return;
    int month = t.tm_mon + 1, day = t.tm_mday, h = t.tm_hour;
    bool datesOn = config.effectFlags & EFFECT_DATES;

    if (datesOn && month == 12 && day == 31 && h == 23 && t.tm_min == 59 && t.tm_sec >= 50) {
        startShow(EFFECT_NEWYEAR, now - (t.tm_sec - 50) * 1000UL, COUNTDOWN_MS + FIREWORKS_MS, "#000000");
        return;
    }
    int slot = h * 60 + t.tm_min;
    if (t.tm_min % 15 != 5 || slot == lastSlot) return;

    // The birthday surprise needs no setting: it plays from 07:00 to 22:00 on 5 May
    if (month == 5 && day == 5 && h >= 7 && h <= 22 && calculateCurrentBrightness(h, t.tm_min, config) > 0.0f) {
        lastSlot = slot;
        startShow(EFFECT_BIRTHDAY, now, birthdayLength(), "#000000");
        return;
    }
    if (!datesOn) return;
    int from = config.chimeFromHour, to = config.chimeToHour;
    if (!((from <= to) ? (h >= from && h <= to) : (h >= from || h <= to))) return;
    if (calculateCurrentBrightness(h, t.tm_min, config) <= 0.0f) return;
    lastSlot = slot;

    for (const SpecialDate &d : config.specialDates) {
        if (d.month == month && d.day == day) {
            startShow(EFFECT_DATES, now, SHOW_MS, d.colour);
            return;
        }
    }
    if (month == 12 && day >= 24 && day <= 26) startShow(EFFECT_XMAS, now, SHOW_MS, "#000000");
}

// --- Rain ripple ---
// Plays at the chosen interval, within the chime hours
static void checkRain(const ConfigSettings &config, unsigned long now) {
    static int lastSlot = -1;
    struct tm t = {};
    if (activeShow || !(config.effectFlags & EFFECT_RAIN) || rainChance() < config.rainThreshold) return;
    if (config.useManualTime || !getLocalTime(&t, 10)) return;
    int h = t.tm_hour, slot = h * 60 + t.tm_min;
    int every = max(1, config.rainEveryMinutes);
    // offset by 2 minutes so it doesn't usually land on the hourly chime
    if (slot % every != 2 % every || slot == lastSlot) return;
    int from = config.chimeFromHour, to = config.chimeToHour;
    if (!((from <= to) ? (h >= from && h <= to) : (h >= from || h <= to))) return;
    if (calculateCurrentBrightness(h, t.tm_min, config) <= 0.0f) return;
    lastSlot = slot;
    startShow(EFFECT_RAIN, now, config.rainSeconds * 1000UL, "#000000");
}

// Blue waves running down both sides from the top, over the clock
static void drawRain(CRGB *leds, const CRGB *clockFrame, int count, unsigned long now) {
    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    for (int i = 0; i < count; i++) {
        int fromTop = abs(i - count / 2);
        float wave = sinf(fromTop * 0.25f - (now - showStart) * 0.008f);
        if (wave <= 0) continue;
        int v = (int)(130 * wave * wave * wave);
        leds[i] += remapColorWW(0, v / 5, v);
    }
}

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

static unsigned long birthdayLength() {
    struct tm t = {};
    bool candles = getLocalTime(&t, 10) && birthdayAge(t.tm_year + 1900) > 0;
    return RAINBOW_MS + (candles ? CANDLES_MS : 0);
}

// A rainbow chasing round the ring with confetti, then one candle for each year
static void drawBirthday(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config,
                         int count, unsigned long now) {
    int hourLED = -10, minuteLED = -10;
    struct tm t = {};
    bool haveTime = getLocalTime(&t, 10);
    if (config.displayTime && haveTime) mapTimeToLEDIndices(t.tm_hour, t.tm_min, count, hourLED, minuteLED);
    float br = haveTime ? max(0.35f, calculateCurrentBrightness(t.tm_hour, t.tm_min, config)) : 1.0f;
    unsigned long age = now - showStart;
    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));

    for (int i = 0; i < count; i++) {
        int toHour = abs(i - hourLED), toMinute = abs(i - minuteLED);
        if (hourLED >= 0 && (min(toHour, count - toHour) <= 2 || min(toMinute, count - toMinute) <= 1)) continue;
        if (age < RAINBOW_MS) {
            CRGB c = CHSV((uint8_t)(i * 256 / count + now / 6), 255, (uint8_t)(110 * br));
            leds[i] = remapColorWW(c.r, c.g, c.b);
        } else {
            leds[i] = CRGB::Black;  // dark sky for the candles
        }
    }
    if (age < RAINBOW_MS) {
        for (int k = 0; k < 4; k++) leds[random(count)] = remapColorWW(150, 150, 150);  // confetti
    } else {
        int candles = haveTime ? birthdayAge(t.tm_year + 1900) : 0;
        int start = count / 2 - ((candles - 1) * 3) / 2;
        for (int k = 0; k < candles; k++) {
            int v = random(70, 130);
            leds[(start + k * 3 + count) % count] = remapColorWW(v, v * 6 / 10, 0);  // flickering flame
        }
    }
}

// Rotating blocks of colour, leaving the hands visible
static void drawBlocks(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config,
                       int count, unsigned long now) {
    int hourLED = -10, minuteLED = -10;
    struct tm t = {};
    if (config.displayTime && getLocalTime(&t, 10)) {
        mapTimeToLEDIndices(t.tm_hour, t.tm_min, count, hourLED, minuteLED);
    }
    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    for (int i = 0; i < count; i++) {
        int toHour = abs(i - hourLED), toMinute = abs(i - minuteLED);
        if (hourLED >= 0 && (min(toHour, count - toHour) <= 2 || min(toMinute, count - toMinute) <= 1)) continue;
        bool first = ((i + now / 150) / 6) % 2 == 0;
        if (activeShow == EFFECT_XMAS) leds[i] = first ? remapColorWW(100, 0, 0) : remapColorWW(0, 100, 0);
        else leds[i] = first ? showColour : remapColorWW(30, 30, 30);
    }
}

// Ten second countdown from the top, then bursts of colour
static void drawNewYear(CRGB *leds, int count, unsigned long now) {
    unsigned long age = now - showStart;
    if (age < COUNTDOWN_MS) {
        int left = 10 - age / 1000;
        fill_solid(leds, NUM_LEDS, CRGB::Black);
        for (int p = 0; p < count * left / 10; p++) {
            leds[(count / 2 + p) % count] = remapColorWW(120, 85, 20);
        }
        return;
    }
    static struct { int centre; unsigned long start; CRGB colour; } bursts[5];
    static unsigned long lastBurst = 0;
    static int next = 0;
    fadeToBlackBy(leds, NUM_LEDS, 40);
    if (now - lastBurst > 300) {
        lastBurst = now;
        CRGB c = CHSV(random(256), 230, 150);
        bursts[next] = { (int)random(count), now, remapColorWW(c.r, c.g, c.b) };
        next = (next + 1) % 5;
    }
    for (auto &b : bursts) {
        int radius = (now - b.start) / 35;
        if (!b.start || radius > 18) continue;
        leds[(b.centre + radius) % count] = b.colour;
        leds[(b.centre - radius + count) % count] = b.colour;
    }
}

// The ring empties clockwise from the top: green, then amber, then red
static void drawTimer(CRGB *leds, int count, unsigned long now) {
    unsigned long age = now - countdownStart;
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    if (age < timerMs) {
        float left = 1.0f - age / (float)timerMs;
        int lit = (int)ceilf(left * count);
        CRGB colour = left > 0.5f ? remapColorWW(0, 90, 0)
                    : left > 0.2f ? remapColorWW(100, 60, 0)
                    : remapColorWW(100, 0, 0);
        for (int p = count - lit; p < count; p++) leds[(count / 2 + p) % count] = colour;
    } else if (age < timerMs + flashMs) {
        if (((age - timerMs) / 500) % 2 == 0) {
            for (int i = 0; i < count; i++) leds[i] = remapColorWW(120, 0, 0);
        }
    } else {
        timerMs = 0;  // finished
    }
    FastLED.show();
}

// CHANGED: draws the effects over the clock frame it is given. Returns true if it
// drew and showed a frame; false means the caller should show the plain clock.
// force skips the frame timer, so the clock can redraw its minute change with
// the effects still showing on top
bool updateEffects(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, bool force) {
    static unsigned long lastFrame = 0, demoStart = 0;
    static int demo = 0;  // effect being tested, 0 = none
    static bool drawing = false, night = false, fullMoon = false;
    static unsigned long nextMeteor = 0;
    static int demoMeteors = 0;
    static unsigned long lastNightCheck = 0;
    unsigned long now = millis();
    if (!force && now - lastFrame < FRAME_MS) return false;
    lastFrame = now;

    // A test is a 12 second timer with a short flash, and never replaces a real one
    if (demoRequested == EFFECT_TIMER) {
        demoRequested = 0;
        if (!timerActive()) {
            countdownStart = now;
            flashMs = 3000;
            timerMs = 12000;
        }
    }
    if (timerRequest >= 0) {
        countdownStart = now;
        flashMs = FLASH_MS;
        timerMs = timerRequest * 1000UL;
        timerRequest = -1;
    }
    if (timerMs) {  // the timer takes over the ring
        demo = 0;
        demoRequested = 0;
        chimePulses = 0;
        activeShow = 0;
        meteor.active = false;
        drawing = true;   // so the clock is put back afterwards
        drawTimer(leds, constrain(config.ledCount, 3, NUM_LEDS), now);
        return true;
    }

    startWeather(config);  // does nothing after the first call
    if (demoRequested == EFFECT_RAIN) {
        startShow(EFFECT_RAIN, now, config.rainSeconds * 1000UL, "#000000");
        demoRequested = 0;
        demo = 0;
        chimePulses = 0;
        meteor.active = false;
    }

    // Test buttons for the date celebrations
    if (demoRequested == EFFECT_DATES || demoRequested == EFFECT_XMAS || demoRequested == EFFECT_NEWYEAR ||
        demoRequested == EFFECT_BIRTHDAY) {
        // the date test uses the first date you have saved
        const char *hex = "#FF00FF";
        for (const SpecialDate &d : config.specialDates) {
            if (d.month) { hex = d.colour; break; }
        }
        startShow(demoRequested, now, demoRequested == EFFECT_NEWYEAR ? 20000 : demoRequested == EFFECT_BIRTHDAY ? birthdayLength() : 10000, hex);
        demoRequested = 0;
        demo = 0;
        chimePulses = 0;
        meteor.active = false;
    }
    if (demoRequested) activeShow = 0;
    if (!demo) checkDates(config, now);
    if (!demo) checkRain(config, now);
    if (activeShow) {
        drawing = true;
        int n = constrain(config.ledCount, 3, NUM_LEDS);
        if (now - showStart >= showMs) activeShow = 0;
        else {
            if (activeShow == EFFECT_NEWYEAR) drawNewYear(leds, n, now);
            else if (activeShow == EFFECT_BIRTHDAY) drawBirthday(leds, clockFrame, config, n, now);
            else if (activeShow == EFFECT_RAIN) drawRain(leds, clockFrame, n, now);
            else drawBlocks(leds, clockFrame, config, n, now);
            FastLED.show();
        }
        return activeShow != 0;
    }

    if (demoRequested == EFFECT_CHIME) {
        demoRequested = 0;
        demo = 0;
        meteor.active = false;
        struct tm t = {};
        getLocalTime(&t, 10);
        startChime(t.tm_hour, now);
    }
    if (demoRequested) {
        chimePulses = 0;
        demo = demoRequested;
        demoRequested = 0;
        demoStart = now;
        demoMeteors = 0;
        meteor.active = false;
        for (Star &s : stars) s.life = 0;
    }
    if (demo && now - demoStart > DEMO_MS) {
        demo = 0;
        meteor.active = false;
        for (Star &s : stars) s.life = 0;
    }
    if (now - lastNightCheck >= 1000) {
        lastNightCheck = now;
        night = isNight(config);
        fullMoon = isFullMoon(config);
    }

    // The chime takes over the ring until it has finished
    if (!demo) checkChime(config, now);
    if (chimePulses) {
        drawChime(leds, clockFrame, config, now);
        return true;
    }

    bool allowed = night && config.brightnessNight > 0;
    bool starsOn = demo ? demo == EFFECT_STARS : allowed && (config.effectFlags & EFFECT_STARS);
    bool meteorsOn = demo ? demo == EFFECT_SHOOTING : allowed && (config.effectFlags & EFFECT_SHOOTING);
    int count = constrain(config.ledCount, 3, NUM_LEDS);

    // Decide when the next shooting star appears
    if (demo == EFFECT_SHOOTING) {
        if (!meteor.active && now - demoStart >= demoMeteors * 3000UL) {
            launchMeteor(now, count);
            demoMeteors++;
        }
    } else if (meteorsOn) {
        if (!nextMeteor || (long)(now - nextMeteor) >= 0) {
            if (nextMeteor) launchMeteor(now, count);
            // every 2 to 8 minutes, or 20 to 90 seconds during a shower
            nextMeteor = now + (isMeteorShower() ? random(20000, 90000) : random(120000, 480000));
        }
    } else {
        nextMeteor = 0;
        meteor.active = false;
    }

    // Sunrise and sunset glow
    float glow = 0;
    bool dusk = false;
    if (demo == EFFECT_GLOW) {
        // test: the dawn glow, then the dusk glow
        unsigned long half = DEMO_MS / 2, age = now - demoStart;
        dusk = age >= half;
        float wave = sinf(PI * (age % half) / (float)half);
        glow = wave * wave;
    } else if (!demo && (config.effectFlags & EFFECT_GLOW)) {
        glow = glowLevel(config, dusk);
    }

    bool moonOn = demo ? demo == EFFECT_FULLMOON
                       : night && fullMoon && (config.effectFlags & EFFECT_FULLMOON);

    // With nothing to animate, leave the plain clock
    if (!starsOn && !meteor.active && !demo && glow <= 0 && !moonOn) {
        bool restored = drawing;
        if (drawing) {  // put the plain clock back
            drawing = false;
            for (Star &s : stars) s.life = 0;
            memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
            FastLED.show();
        }
        return restored;
    }
    drawing = true;

    // A test uses a dark ring so the effect can be seen at any time or phase
    if (demo == EFFECT_STARS || demo == EFFECT_SHOOTING) fill_solid(leds, NUM_LEDS, CRGB::Black);
    else memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    if (moonOn) drawFullMoon(leds, clockFrame, config, count, now, demo == EFFECT_FULLMOON);
    if (glow > 0) drawGlow(leds, count, glow, dusk);

    for (Star &s : stars) {
        if (!starsOn) break;
        if (s.life && now - s.start >= s.life) s.life = 0;

        // Now and then start a new star in a free slot
        if (!s.life && random(100) < (demo ? 8 : 1)) {
            s.led = random(count);
            s.start = now;
            s.life = random(1200, 3500);
            s.peak = demo ? random(60, 140)
                          : max(8, (int)(255 * config.brightnessNight * random(40, 101) / 100));
        }
        if (!s.life) continue;

        // Only draw on dark sky, one LED clear of the moon and hands
        if (leds[s.led] || clockFrame[(s.led + 1) % count] || clockFrame[(s.led + count - 1) % count]) {
            if (!demo) continue;
        }
        float wave = sinf(PI * (now - s.start) / (float)s.life);  // fade in and out
        int v = (int)(s.peak * wave * wave);
        leds[s.led] = remapColorWW(v * 4 / 5, v * 9 / 10, v);  // slightly blue white
    }
    if (meteor.active) {
        const CRGB *sky = demo ? nullptr : clockFrame;  // a test has nothing to hide behind
        int peak = demo ? 220 : constrain((int)(400 * config.brightnessNight), 30, 255);
        drawMeteor(leds, sky, now, count, peak);
    }
    FastLED.show();
    return true;
}
