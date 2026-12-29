#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "ClockParts.h"
#include "Effects.h"
#include "Ring.h"

// Swap channels to suit the strip's colour order (FastLED is set to RGB)
CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b) {
    return CRGB(g, r, b);
}

static CRGB picture[NUM_LEDS];     // the moon, hour hand and minute hand. The second hand goes on top
float handScale = 1.0f;            // how wide the hands are, as a share of their settings
static bool pictureKnown = false;  // false until the clock is first drawn, and while it is off

// Shows the clock with any effect (glow, stars...) drawn on top
static void showWithEffects() {
    if (!updateEffects(leds, clockFrame, config, true)) {
        memcpy(leds, clockFrame, NUM_LEDS * sizeof(CRGB));
        FastLED.show();
    }
}

// --- Changing from one clock picture to the next ---
// The change is spread over many passes of the main loop, so nothing else has to wait. When a
// minute passes, the hands sweep through several pictures, each fading into the next.
// Otherwise there is a single fade to the new picture.
const unsigned long STEP_MS = 20;         // time between steps
const unsigned long SWEEP_MS = 225;       // for each picture of a sweep
const unsigned long FADE_MS = 600;        // for a single fade
const int SWEEP_PICTURES = 8;

struct Change {
    bool running = false;
    unsigned long start, lastStep;
    unsigned long pictureMs;       // how long each picture takes to fade in
    int pictures, current;         // how many pictures, and which one is fading in (from 0)
    int fromMinute, toMinute;      // minutes after midnight
    float moonPhase, moonLevel, handLevel;
    Hands hands;                   // where they are in the picture that is fading in
    ConfigSettings settings;       // as they were at the start, so a save cannot alter it half way
    CRGB from[NUM_LEDS], to[NUM_LEDS];
};
static Change change;

// Works out the picture that is fading in
static void drawPicture() {
    const Change &c = change;
    // minutes after midnight, with a fraction during a sweep
    float t = c.pictures == 1 ? c.toMinute : c.fromMinute + (c.current + 1) / (float)c.pictures;
    const int count = ringSize(c.settings);
    const int hour = ((int)t / 60) % 24;
    const float minute = fmod(t, 60.0f);
    change.hands = placeHands(hour, minute, count, c.settings, handScale);
    generateLEDStripBuffer(hour, minute, c.moonPhase, ledBuffer, count, c.settings, c.moonLevel, c.handLevel);
    for (int i = 0; i < NUM_LEDS; i++) {
        if (i >= count) { change.to[i] = CRGB::Black; continue; }  // not on this ring
        change.to[i] = remapColorWW(ledBuffer[i].r, ledBuffer[i].g, ledBuffer[i].b);
    }
}

// Starts changing to the current time and moon.
// Returns false if it needs the real time and it has not synced yet, so the loop tries again
bool startClockChange(unsigned long now) {
    struct tm timeInfo = {};
    bool synced = getLocalTime(&timeInfo, 10);

    if (!synced && (!config.useManualTime || !config.useManualMoonPhase)) {
        return false;
    }

    int displayHour = config.useManualTime ? config.testHour : timeInfo.tm_hour;
    int displayMinute = config.useManualTime ? config.testMinute : timeInfo.tm_min;

    // Sweep if time has moved on by one minute, otherwise just fade
    static int lastShown = -1;  // minutes after midnight
    int total = displayHour * 60 + displayMinute;
    bool sweep = lastShown >= 0 && (total - lastShown + 1440) % 1440 == 1;

    change.running = true;
    change.start = change.lastStep = now;
    change.pictures = sweep ? SWEEP_PICTURES : 1;
    change.pictureMs = sweep ? SWEEP_MS : FADE_MS;
    change.current = 0;
    change.fromMinute = lastShown;
    change.toMinute = total;
    change.moonPhase = config.useManualMoonPhase ? config.moonPhase : calculateMoonPhase(time(nullptr));
    change.moonLevel = calculateCurrentBrightness(displayHour, displayMinute, config);
    change.handLevel = calculateHandBrightness(displayHour, displayMinute, config) *
                       handBrightnessScale(config, change.moonPhase);
    handScale = handWidthScale(config, change.moonPhase);
    change.settings = config;
    change.settings.clockEnabled = config.displayTime;
    memcpy(change.from, picture, sizeof(change.from));
    drawPicture();
    pictureKnown = true;
    lastShown = total;
    return true;
}

// Takes the next step of a change. Returns false if there is nothing to do
static bool stepChange(unsigned long now) {
    if (!change.running || now - change.lastStep < STEP_MS) return false;
    change.lastStep = now;

    unsigned long age = now - change.start;
    while (change.current < change.pictures - 1 && age >= (change.current + 1) * change.pictureMs) {
        memcpy(change.from, change.to, sizeof(change.from));
        change.current++;
        drawPicture();
    }
    age -= change.current * change.pictureMs;
    if (age >= change.pictureMs) {
        memcpy(picture, change.to, sizeof(change.to));
        change.running = false;
    } else {
        for (int i = 0; i < NUM_LEDS; i++) {
            picture[i] = blend(change.from[i], change.to[i], age * 255 / change.pictureMs);
        }
    }
    return true;
}

// --- The second hand ---
// It goes over the other hands, except any that are narrower. It moves on by one LED at a time,
// and keeps to the real time even while a manual time is shown.
int secondLED = -10;

static int findSecondHand() {
    const ConfigSettings &c = change.settings;  // those the picture was drawn with
    if (!pictureKnown || !c.secondHand || !c.clockEnabled) return -10;
    struct timeval t;
    gettimeofday(&t, nullptr);
    if (t.tv_sec < 1577836800) return -10;      // the time is not known yet
    return secondHandLED(t.tv_sec % 60 + t.tv_usec / 1000000.0f, ringSize(c));
}

// Moves the hands. The effects go back on top every time, so a glow or shimmer does not
// disappear while the minute changes
void updateClock(unsigned long now) {
    bool changed = stepChange(now);
    int led = findSecondHand();
    if (!changed && led == secondLED) return;

    secondLED = led;
    memcpy(clockFrame, picture, sizeof(picture));
    if (led >= 0) {
        RGBColor c = hexToRgb(change.settings.colorSecond);
        const CRGB colour = remapColorWW(c.r * change.handLevel, c.g * change.handLevel, c.b * change.handLevel);
        const int count = ringSize(change.settings);
        const float side = change.settings.secondWidth / 2 * handScale;
        const int reach = (int)ceilf(side);
        for (int i = -reach; i <= reach; i++) {
            const int at = ringIndex(led + i, count);
            const float k = handStrength(abs(i), side) * secondHandShows(change.hands, at, count, side);
            clockFrame[at] = blend(clockFrame[at], colour, (uint8_t)(255 * k));
        }
    }
    showWithEffects();
}

void clearClock() {
    change.running = false;
    pictureKnown = false;
    secondLED = -10;
    memset(picture, 0, sizeof(picture));
    memset(clockFrame, 0, sizeof(clockFrame));
}
