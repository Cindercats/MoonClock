#include "EffectParts.h"

// Decides which effects are shown. The effects themselves are in the Effect*.cpp files.

// Every effect, most important first. Layers are drawn in this order, so later ones are on top.
static const Effect *const effects[] = {
    &timerEffect,
    &newYearEffect, &birthdayEffect, &datesEffect, &christmasEffect, &snowEffect, &rainEffect, &paganEffect,
    &chimeEffect,
    &fullMoonEffect, &glowEffect, &starsEffect, &shootingEffect,
};
const int EFFECT_COUNT = sizeof(effects) / sizeof(effects[0]);

const unsigned long FRAME_MS = 30;        // time between animation frames
const int MAX_OPTIONS = 100;              // a test is passed on as effect number * this + option

static const Effect *playing = nullptr;   // the one that has the ring, or a layer being tested
static Play play;
static int testRequested = -1;
static bool covered = false;              // something has been drawn over the clock

int findEffectTest(const char *name) {
    for (int i = 0; i < EFFECT_COUNT; i++) {
        size_t length = strlen(effects[i]->name);
        if (strncmp(name, effects[i]->name, length) != 0) continue;
        const char *rest = name + length;  // nothing, or the number of an option
        if (strspn(rest, "0123456789") == strlen(rest) && strlen(rest) <= 2) return i * MAX_OPTIONS + atoi(rest);
    }
    return -1;
}

void requestEffectTest(int test) { testRequested = test; }

bool ringBusy() {
    return timerWaiting() || (playing && (playing->role == ROLE_URGENT || playing->role == ROLE_SHOW));
}

static void finish() {
    if (playing && playing->stop) playing->stop();
    playing = nullptr;
}

static void stopLayers() {
    for (const Effect *e : effects) {
        if (e->role == ROLE_LAYER && e->stop) e->stop();
    }
}

static void begin(const Effect *e, const Frame &f, bool test, int option) {
    finish();
    playing = e;
    play = Play();
    play.start = f.now;
    play.test = test;
    play.option = option;
    if (e->role == ROLE_LAYER) play.length = LAYER_TEST_MS;
    if (e->start) e->start(f, play);
}

// Starts whatever should have the ring now, if anything
static void choose(const Frame &f) {
    for (const Effect *e : effects) {
        if (e->role == ROLE_URGENT && e->due(f)) {
            stopLayers();
            begin(e, f, false, 0);
        }
    }
    int test = testRequested;
    testRequested = -1;
    if (playing && playing->role == ROLE_URGENT) return;  // and a test cannot interrupt it

    if (test >= 0 && test < EFFECT_COUNT * MAX_OPTIONS) {
        stopLayers();
        begin(effects[test / MAX_OPTIONS], f, true, test % MAX_OPTIONS);
    }
    for (const Effect *e : effects) {
        if (playing) return;
        if (e->role != ROLE_LAYER && e->due(f)) begin(e, f, false, 0);
    }
}

// Draws every layer that is due over the clock. Returns false if there are none.
static bool drawLayers(const Frame &f) {
    bool due[EFFECT_COUNT], any = false;
    for (int i = 0; i < EFFECT_COUNT; i++) {
        due[i] = effects[i]->role == ROLE_LAYER && effects[i]->due(f);
        any = any || due[i];
    }
    if (!any) return false;
    f.startFromClock();
    const Play untimed;  // layers last for as long as they are due
    for (int i = 0; i < EFFECT_COUNT; i++) {
        if (due[i]) effects[i]->draw(f, untimed);
    }
    return true;
}

// Draws the effects over the clock frame it is given. Returns true if it
// drew and showed a frame; false means the caller should show the plain clock.
// force skips the frame timer, so the clock can redraw its minute change with
// the effects still showing on top
bool updateEffects(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, bool force) {
    static unsigned long lastFrame = 0;
    unsigned long now = millis();
    if (!force && now - lastFrame < FRAME_MS) return false;
    lastFrame = now;
    const Frame f(leds, clockFrame, config, now);

    choose(f);
    if (playing) {
        if (playing->role == ROLE_LAYER) f.startFromClock();  // a layer being tested
        if (play.age(f) >= play.length || !playing->draw(f, play)) {
            finish();
            return false;  // the next frame puts the clock back
        }
        covered = true;
    } else if (drawLayers(f)) {
        covered = true;
    } else {
        if (!covered) return false;
        covered = false;
        stopLayers();
        f.startFromClock();  // put the plain clock back
    }
    FastLED.show();
    return true;
}
