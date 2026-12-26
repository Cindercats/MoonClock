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
unsigned long showStartTime() { return showStart; }
void stopShow() { activeShow = 0; }

void startShow(int type, unsigned long start, unsigned long length, const char *hex) {
    activeShow = type;
    showStart = start;
    showMs = length;
    RGBColor c = hexToRgb(hex);
    showColour = remapColorWW(c.r / 2, c.g / 2, c.b / 2);
}

static unsigned long birthdayLength();  // defined further down

// New Year starts at 23:59:50. Other dates play at 5, 20, 35 and 50 minutes
void checkDates(const ConfigSettings &config, unsigned long now) {
    static long lastSlot = -1;
    struct tm t = {};
    if (activeShow || config.useManualTime || !getLocalTime(&t, 10)) return;
    int month = t.tm_mon + 1, day = t.tm_mday, h = t.tm_hour;
    bool datesOn = config.effectFlags & EFFECT_DATES;

    if (datesOn && month == 12 && day == 31 && h == 23 && t.tm_min == 59 && t.tm_sec >= 50) {
        startShow(EFFECT_NEWYEAR, now - (t.tm_sec - 50) * 1000UL, COUNTDOWN_MS + FIREWORKS_MS, "#000000");
        return;
    }
    long slot = minuteStamp(t);
    if (t.tm_min % 15 != 5 || slot == lastSlot) return;

    // The birthday surprise needs no setting: it plays from 07:00 to 22:00 on 5 May
    if (month == 5 && day == 5 && h >= 7 && h <= 22 && calculateCurrentBrightness(h, t.tm_min, config) > 0.0f) {
        lastSlot = slot;
        startShow(EFFECT_BIRTHDAY, now, birthdayLength(), "#000000");
        return;
    }
    if (!datesOn) return;
    int from = config.chimeFromHour, to = config.chimeToHour;
    if (!inHoursInclusive(h, from, to)) return;
    if (calculateCurrentBrightness(h, t.tm_min, config) <= 0.0f) return;
    lastSlot = slot;

    for (const SpecialDate &d : config.specialDates) {
        if (specialDateMatches(d, month, day, t.tm_year + 1900)) {
            startShow(EFFECT_DATES, now, SHOW_MS, d.colour);
            return;
        }
    }
    if (month == 12 && day >= 24 && day <= 26) startShow(EFFECT_XMAS, now, SHOW_MS, "#000000");
}

// --- Rain ripple and snow warning ---
// Plays at the chosen interval, within the chime hours. When snow is expected the
// snow show plays instead of the rain ripple, using the same interval and length.
void checkRain(const ConfigSettings &config, unsigned long now) {
    static long lastSlot = -1;
    struct tm t = {};
    bool snow = (config.effectFlags & EFFECT_SNOW) && snowChance() >= config.snowThreshold;
    bool rain = (config.effectFlags & EFFECT_RAIN) && rainChance() >= config.rainThreshold;
    if (activeShow || !(snow || rain)) return;
    if (config.useManualTime || !getLocalTime(&t, 10)) return;
    int h = t.tm_hour, minutes = h * 60 + t.tm_min;
    long slot = minuteStamp(t);
    int every = max(1, config.rainEveryMinutes);
    // offset by 2 minutes so it doesn't usually land on the hourly chime
    if (minutes % every != 2 % every || slot == lastSlot) return;
    int from = config.chimeFromHour, to = config.chimeToHour;
    if (!inHoursInclusive(h, from, to)) return;
    if (calculateCurrentBrightness(h, t.tm_min, config) <= 0.0f) return;
    lastSlot = slot;
    startShow(snow ? EFFECT_SNOW : EFFECT_RAIN, now, config.rainSeconds * 1000UL, "#000000");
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

// Snowflakes drifting down both sides from the top, over the clock: small white-blue
// lights that fall slowly and twinkle, with a faint tail. They fade in and out.
static void drawSnow(CRGB *leds, const CRGB *clockFrame, int count, unsigned long now) {
    memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
    const int half = count / 2;
    if (half < 4) return;
    unsigned long age = now - showStart;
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
            if (i < 0 || i >= count) continue;
            int v = (int)(110 * envelope * twinkle) >> (tail * 2);
            leds[i] += remapColorWW(v * 9 / 10, v, v * 12 / 10 > 255 ? 255 : v * 12 / 10);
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
        if (nearHand(i, count, hourLED, minuteLED)) continue;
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
            leds[ringIndex(start + k * 3, count)] = remapColorWW(v, v * 6 / 10, 0);  // flickering flame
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
        if (nearHand(i, count, hourLED, minuteLED)) continue;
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
        leds[ringIndex(b.centre + radius, count)] = b.colour;
        leds[ringIndex(b.centre - radius, count)] = b.colour;
    }
}

// The web page's test buttons
void startRainTest(const ConfigSettings &config, unsigned long now) {
    startShow(EFFECT_RAIN, now, config.rainSeconds * 1000UL, "#000000");
}

void startSnowTest(const ConfigSettings &config, unsigned long now) {
    startShow(EFFECT_SNOW, now, config.rainSeconds * 1000UL, "#000000");
}

void startDateTest(int type, const ConfigSettings &config, unsigned long now) {
    // the date test uses the first date you have saved
    const char *hex = "#FF00FF";
    for (const SpecialDate &d : config.specialDates) {
        if (d.month) { hex = d.colour; break; }
    }
    startShow(type, now, type == EFFECT_NEWYEAR ? 20000 : type == EFFECT_BIRTHDAY ? birthdayLength() : 10000, hex);
}

bool updateShow(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, int n, unsigned long now) {
    if (now - showStart >= showMs) activeShow = 0;
    else {
        if (activeShow == EFFECT_NEWYEAR) drawNewYear(leds, n, now);
        else if (activeShow == EFFECT_BIRTHDAY) drawBirthday(leds, clockFrame, config, n, now);
        else if (activeShow == EFFECT_RAIN) drawRain(leds, clockFrame, n, now);
        else if (activeShow == EFFECT_SNOW) drawSnow(leds, clockFrame, n, now);
        else if (activeShow == EFFECT_PAGAN) drawPagan(leds, clockFrame, config, n, now, now - showStart);
        else drawBlocks(leds, clockFrame, config, n, now);
        FastLED.show();
    }
    return activeShow != 0;
}
