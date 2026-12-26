#include "EffectParts.h"
#include "Pagan.h"

// The effects themselves are in the Effect*.cpp files. This file decides which one
// is shown, handles the web page's test buttons, and draws them over the clock.

const unsigned long DEMO_MS = 15000;      // length of the web page test
const unsigned long FRAME_MS = 30;        // time between animation frames

static int demoRequested = 0;    // which effect to test

void requestDemo(int effect) { demoRequested = effect; }

bool ringBusy() { return timerActive() || showActive(); }

// Draws the effects over the clock frame it is given. Returns true if it
// drew and showed a frame; false means the caller should show the plain clock.
// force skips the frame timer, so the clock can redraw its minute change with
// the effects still showing on top
bool updateEffects(CRGB *leds, const CRGB *clockFrame, const ConfigSettings &config, bool force) {
    static unsigned long lastFrame = 0, demoStart = 0;
    static int demo = 0;  // effect being tested, 0 = none
    static bool drawing = false;
    static unsigned long nextMeteor = 0;
    static int demoMeteors = 0;
    unsigned long now = millis();
    if (!force && now - lastFrame < FRAME_MS) return false;
    lastFrame = now;
    const Frame f(leds, clockFrame, config, now);

    if (demoRequested == EFFECT_TIMER) {
        demoRequested = 0;
        startTimerTest(now);
    }
    applyTimerRequest(now);
    if (timerRunning()) {  // the timer takes over the ring
        demo = 0;
        demoRequested = 0;
        stopChime();
        stopShow();
        stopMeteor();
        drawing = true;   // so the clock is put back afterwards
        drawTimer(f);
        return true;
    }

    if (demoRequested == EFFECT_RAIN || demoRequested == EFFECT_SNOW) {
        if (demoRequested == EFFECT_SNOW) startSnowTest(f);
        else startRainTest(f);
        demoRequested = 0;
        demo = 0;
        stopChime();
        stopMeteor();
    }

    // Test buttons for the pagan days
    if (demoRequested >= EFFECT_PAGAN_TEST && demoRequested < EFFECT_PAGAN_TEST + PAGAN_KIND_COUNT) {
        startPaganTest(demoRequested - EFFECT_PAGAN_TEST, now);
        demoRequested = 0;
        demo = 0;
        stopChime();
        stopMeteor();
    }

    // Test buttons for the date celebrations
    if (demoRequested == EFFECT_DATES || demoRequested == EFFECT_XMAS || demoRequested == EFFECT_NEWYEAR ||
        demoRequested == EFFECT_BIRTHDAY) {
        startDateTest(demoRequested, f);
        demoRequested = 0;
        demo = 0;
        stopChime();
        stopMeteor();
    }
    if (demoRequested) stopShow();
    if (!demo) checkDates(f);
    if (!demo) checkRain(f);
    if (!demo) checkPagan(f);
    if (showActive()) {
        drawing = true;
        return updateShow(f);
    }

    if (demoRequested == EFFECT_CHIME) {
        demoRequested = 0;
        demo = 0;
        stopMeteor();
        startChime(f.when.local.tm_hour, now);
    }
    if (demoRequested) {
        stopChime();
        demo = demoRequested;
        demoRequested = 0;
        demoStart = now;
        demoMeteors = 0;
        stopMeteor();
        clearStars();
    }
    if (demo && now - demoStart > DEMO_MS) {
        demo = 0;
        stopMeteor();
        clearStars();
    }

    // The chime takes over the ring until it has finished
    if (!demo) checkChime(f);
    if (chimeActive()) {
        drawChime(f);
        return true;
    }

    bool allowed = f.night && config.brightnessNight > 0;
    bool starsOn = demo ? demo == EFFECT_STARS : allowed && (config.effectFlags & EFFECT_STARS);
    bool meteorsOn = demo ? demo == EFFECT_SHOOTING : allowed && (config.effectFlags & EFFECT_SHOOTING);

    // Decide when the next shooting star appears
    if (demo == EFFECT_SHOOTING) {
        if (!meteorActive() && now - demoStart >= demoMeteors * 3000UL) {
            launchMeteor(now, f.count);
            demoMeteors++;
        }
    } else if (meteorsOn) {
        if (!nextMeteor || (long)(now - nextMeteor) >= 0) {
            if (nextMeteor) launchMeteor(now, f.count);
            // every 2 to 8 minutes, or 20 to 90 seconds during a shower
            nextMeteor = now + (isMeteorShower(f) ? random(20000, 90000) : random(120000, 480000));
        }
    } else {
        nextMeteor = 0;
        stopMeteor();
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
        glow = glowLevel(f, dusk);
    }

    bool moonOn = demo ? demo == EFFECT_FULLMOON
                       : f.night && f.fullMoon && (config.effectFlags & EFFECT_FULLMOON);

    // With nothing to animate, leave the plain clock
    if (!starsOn && !meteorActive() && !demo && glow <= 0 && !moonOn) {
        bool restored = drawing;
        if (drawing) {  // put the plain clock back
            drawing = false;
            clearStars();
            f.startFromClock();
            FastLED.show();
        }
        return restored;
    }
    drawing = true;

    // A test uses a dark ring so the effect can be seen at any time or phase
    if (demo == EFFECT_STARS || demo == EFFECT_SHOOTING) fill_solid(leds, NUM_LEDS, CRGB::Black);
    else f.startFromClock();
    if (moonOn) drawFullMoon(f, demo == EFFECT_FULLMOON);
    if (glow > 0) drawGlow(f, glow, dusk);

    if (starsOn) drawStars(f, demo != 0);
    if (meteorActive()) drawMeteor(f, demo != 0);
    FastLED.show();
    return true;
}
