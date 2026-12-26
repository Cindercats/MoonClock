#include "EffectParts.h"
#include "Weather.h"

// --- Special dates ---
const unsigned long SHOW_MS = 20000;       // length of a date celebration
const unsigned long COUNTDOWN_MS = 10000;  // New Year countdown
const unsigned long FIREWORKS_MS = 60000;  // fireworks after midnight

static int activeShow = 0;   // 0, EFFECT_DATES, EFFECT_XMAS or EFFECT_NEWYEAR
static unsigned long showStart = 0, showMs = 0;
static CRGB showColour;

bool showActive() { return activeShow != 0; }
void stopShow() { activeShow = 0; }

void startShow(int type, unsigned long start, unsigned long length, const char *hex) {
    activeShow = type;
    showStart = start;
    showMs = length;
    RGBColor c = hexToRgb(hex);
    showColour = remapColorWW(c.r / 2, c.g / 2, c.b / 2);
}

static unsigned long birthdayLength(const Frame &f);  // defined further down

// New Year starts at 23:59:50. Other dates play at 5, 20, 35 and 50 minutes
void checkDates(const Frame &f) {
    static Schedule schedule;
    const struct tm &t = f.when.local;
    if (activeShow || !f.when.known || f.when.manual) return;
    int month = t.tm_mon + 1, day = t.tm_mday;
    bool datesOn = f.config.effectFlags & EFFECT_DATES;

    // the countdown ignores the chime hours and the brightness
    if (datesOn && month == 12 && day == 31 && t.tm_hour == 23 && t.tm_min == 59 && t.tm_sec >= 50) {
        startShow(EFFECT_NEWYEAR, f.now - (t.tm_sec - 50) * 1000UL, COUNTDOWN_MS + FIREWORKS_MS, "#000000");
        return;
    }
    bool rightMinute = t.tm_min % 15 == 5;

    // The birthday surprise needs no setting: it plays from 07:00 to 22:00 on 5 May
    if (month == 5 && day == 5 && schedule.due(f.when, rightMinute, 7, 22)) {
        schedule.played(f.when);
        startShow(EFFECT_BIRTHDAY, f.now, birthdayLength(f), "#000000");
        return;
    }
    if (!datesOn || !schedule.due(f.when, rightMinute, f.config.chimeFromHour, f.config.chimeToHour)) return;
    schedule.played(f.when);

    for (const SpecialDate &d : f.config.specialDates) {
        if (specialDateMatches(d, month, day, t.tm_year + 1900)) {
            startShow(EFFECT_DATES, f.now, SHOW_MS, d.colour);
            return;
        }
    }
    if (month == 12 && day >= 24 && day <= 26) startShow(EFFECT_XMAS, f.now, SHOW_MS, "#000000");
}

// --- Rain ripple and snow warning ---
// Plays at the chosen interval, within the chime hours. When snow is expected the
// snow show plays instead of the rain ripple, using the same interval and length.
void checkRain(const Frame &f) {
    static Schedule schedule;
    const struct tm &t = f.when.local;
    bool snow = (f.config.effectFlags & EFFECT_SNOW) && snowChance() >= f.config.snowThreshold;
    bool rain = (f.config.effectFlags & EFFECT_RAIN) && rainChance() >= f.config.rainThreshold;
    if (activeShow || !(snow || rain)) return;
    // offset by 2 minutes so it doesn't usually land on the hourly chime
    int every = max(1, f.config.rainEveryMinutes);
    bool rightMinute = (t.tm_hour * 60 + t.tm_min) % every == 2 % every;
    if (!schedule.due(f.when, rightMinute, f.config.chimeFromHour, f.config.chimeToHour)) return;
    schedule.played(f.when);
    startShow(snow ? EFFECT_SNOW : EFFECT_RAIN, f.now, f.config.rainSeconds * 1000UL, "#000000");
}

// Blue waves running down both sides from the top, over the clock
static void drawRain(const Frame &f) {
    f.startFromClock();
    for (int i = 0; i < f.count; i++) {
        int fromTop = abs(i - f.count / 2);
        float wave = sinf(fromTop * 0.25f - (f.now - showStart) * 0.008f);
        if (wave <= 0) continue;
        int v = (int)(130 * wave * wave * wave);
        f.leds[i] += remapColorWW(0, v / 5, v);
    }
}

// Snowflakes drifting down both sides from the top, over the clock: small white-blue
// lights that fall slowly and twinkle, with a faint tail. They fade in and out.
static void drawSnow(const Frame &f) {
    f.startFromClock();
    const int half = f.count / 2;
    if (half < 4) return;
    unsigned long age = f.now - showStart;
    float seconds = age / 1000.0f;
    float envelope = 1.0f;
    if (age < 1500) envelope = age / 1500.0f;
    else if (showMs - age < 1500) envelope = (showMs - age) / 1500.0f;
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
            int v = (int)(110 * envelope * twinkle) >> (tail * 2);
            f.leds[i] += remapColorWW(v * 9 / 10, v, v * 12 / 10 > 255 ? 255 : v * 12 / 10);
        }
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

static unsigned long birthdayLength(const Frame &f) {
    bool candles = f.when.known && birthdayAge(f.when.local.tm_year + 1900) > 0;
    return RAINBOW_MS + (candles ? CANDLES_MS : 0);
}

// A rainbow chasing round the ring with confetti, then one candle for each year
static void drawBirthday(const Frame &f) {
    const float br = f.level(0.35f);
    unsigned long age = f.now - showStart;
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
}

// Rotating blocks of colour, leaving the hands visible
static void drawBlocks(const Frame &f) {
    f.startFromClock();
    for (int i = 0; i < f.count; i++) {
        if (f.onHand(i)) continue;
        bool first = ((i + f.now / 150) / 6) % 2 == 0;
        if (activeShow == EFFECT_XMAS) f.leds[i] = first ? remapColorWW(100, 0, 0) : remapColorWW(0, 100, 0);
        else f.leds[i] = first ? showColour : remapColorWW(30, 30, 30);
    }
}

// Ten second countdown from the top, then bursts of colour
static void drawNewYear(const Frame &f) {
    unsigned long age = f.now - showStart;
    if (age < COUNTDOWN_MS) {
        int left = 10 - age / 1000;
        fill_solid(f.leds, NUM_LEDS, CRGB::Black);
        for (int p = 0; p < f.count * left / 10; p++) {
            f.leds[(f.count / 2 + p) % f.count] = remapColorWW(120, 85, 20);
        }
        return;
    }
    static struct { int centre; unsigned long start; CRGB colour; } bursts[5];
    static unsigned long lastBurst = 0;
    static int next = 0;
    fadeToBlackBy(f.leds, NUM_LEDS, 40);
    if (f.now - lastBurst > 300) {
        lastBurst = f.now;
        CRGB c = CHSV(random(256), 230, 150);
        bursts[next] = { (int)random(f.count), f.now, remapColorWW(c.r, c.g, c.b) };
        next = (next + 1) % 5;
    }
    const int widest = ringLength(18, f.count);
    for (auto &b : bursts) {
        int radius = (int)((f.now - b.start) * ringScale(f.count) / 35);
        if (!b.start || radius > widest) continue;
        f.leds[ringIndex(b.centre + radius, f.count)] = b.colour;
        f.leds[ringIndex(b.centre - radius, f.count)] = b.colour;
    }
}

// The web page's test buttons
void startRainTest(const Frame &f) {
    startShow(EFFECT_RAIN, f.now, f.config.rainSeconds * 1000UL, "#000000");
}

void startSnowTest(const Frame &f) {
    startShow(EFFECT_SNOW, f.now, f.config.rainSeconds * 1000UL, "#000000");
}

void startDateTest(int type, const Frame &f) {
    // the date test uses the first date you have saved
    const char *hex = "#FF00FF";
    for (const SpecialDate &d : f.config.specialDates) {
        if (d.month) { hex = d.colour; break; }
    }
    startShow(type, f.now, type == EFFECT_NEWYEAR ? 20000 : type == EFFECT_BIRTHDAY ? birthdayLength(f) : 10000, hex);
}

bool updateShow(const Frame &f) {
    if (f.now - showStart >= showMs) activeShow = 0;
    else {
        if (activeShow == EFFECT_NEWYEAR) drawNewYear(f);
        else if (activeShow == EFFECT_BIRTHDAY) drawBirthday(f);
        else if (activeShow == EFFECT_RAIN) drawRain(f);
        else if (activeShow == EFFECT_SNOW) drawSnow(f);
        else if (activeShow == EFFECT_PAGAN) drawPagan(f, f.now - showStart);
        else drawBlocks(f);
        FastLED.show();
    }
    return activeShow != 0;
}
