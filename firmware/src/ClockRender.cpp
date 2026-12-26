#include <time.h>
#include <math.h>
#include "ClockParts.h"
#include "Effects.h"
#include "Ring.h"

// Swap channels to suit the strip's colour order (FastLED is set to RGB)
CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b) {
    return CRGB(g, r, b);
}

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
    float moonPhase, brightness;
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
    generateLEDStripBuffer(((int)t / 60) % 24, fmod(t, 60.0f), c.moonPhase, ledBuffer, count, c.settings);
    for (int i = 0; i < NUM_LEDS; i++) {
        if (i >= count) { change.to[i] = CRGB::Black; continue; }  // not on this ring
        CRGB k = remapColorWW(ledBuffer[i].r, ledBuffer[i].g, ledBuffer[i].b);
        change.to[i] = CRGB(k.r * c.brightness, k.g * c.brightness, k.b * c.brightness);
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
    change.brightness = calculateCurrentBrightness(displayHour, displayMinute, config);
    change.settings = config;
    change.settings.clockEnabled = config.displayTime;
    memcpy(change.from, clockFrame, sizeof(change.from));
    drawPicture();
    lastShown = total;
    return true;
}

// Takes the next step of a change, if there is one. The effects go back on top of every
// step, so a glow or shimmer does not disappear while the minute changes
void updateClockChange(unsigned long now) {
    if (!change.running || now - change.lastStep < STEP_MS) return;
    change.lastStep = now;

    unsigned long age = now - change.start;
    while (change.current < change.pictures - 1 && age >= (change.current + 1) * change.pictureMs) {
        memcpy(change.from, change.to, sizeof(change.from));
        change.current++;
        drawPicture();
    }
    age -= change.current * change.pictureMs;
    if (age >= change.pictureMs) {
        memcpy(clockFrame, change.to, sizeof(change.to));
        change.running = false;
    } else {
        for (int i = 0; i < NUM_LEDS; i++) {
            clockFrame[i] = blend(change.from[i], change.to[i], age * 255 / change.pictureMs);
        }
    }
    showWithEffects();
}

void stopClockChange() { change.running = false; }
