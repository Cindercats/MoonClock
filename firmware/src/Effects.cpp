#include "EffectParts.h"
#include "Weather.h"
#include "Pagan.h"

// The effects themselves are in the Effect*.cpp files. This file decides which one
// is shown, handles the web page's test buttons, and draws them over the clock.

const unsigned long DEMO_MS = 15000;      // length of the web page test
const unsigned long FRAME_MS = 30;        // time between animation frames

static volatile int demoRequested = 0;    // which effect to test

void requestDemo(int effect) { demoRequested = effect; }

bool ringBusy() { return timerActive() || showActive(); }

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
        drawTimer(leds, constrain(config.ledCount, MIN_LED_COUNT, NUM_LEDS), now);
        return true;
    }

    startWeather(config);  // does nothing after the first call
    if (demoRequested == EFFECT_RAIN || demoRequested == EFFECT_SNOW) {
        if (demoRequested == EFFECT_SNOW) startSnowTest(config, now);
        else startRainTest(config, now);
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
        startDateTest(demoRequested, config, now);
        demoRequested = 0;
        demo = 0;
        stopChime();
        stopMeteor();
    }
    if (demoRequested) stopShow();
    if (!demo) checkDates(config, now);
    if (!demo) checkRain(config, now);
    if (!demo) checkPagan(config, now);
    if (showActive()) {
        drawing = true;
        return updateShow(leds, clockFrame, config, constrain(config.ledCount, MIN_LED_COUNT, NUM_LEDS), now);
    }

    if (demoRequested == EFFECT_CHIME) {
        demoRequested = 0;
        demo = 0;
        stopMeteor();
        struct tm t = {};
        getLocalTime(&t, 10);
        startChime(t.tm_hour, now);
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
    if (now - lastNightCheck >= 1000) {
        lastNightCheck = now;
        night = isNight(config);
        fullMoon = isFullMoon(config);
    }

    // The chime takes over the ring until it has finished
    if (!demo) checkChime(config, now);
    if (chimeActive()) {
        drawChime(leds, clockFrame, config, now);
        return true;
    }

    bool allowed = night && config.brightnessNight > 0;
    bool starsOn = demo ? demo == EFFECT_STARS : allowed && (config.effectFlags & EFFECT_STARS);
    bool meteorsOn = demo ? demo == EFFECT_SHOOTING : allowed && (config.effectFlags & EFFECT_SHOOTING);
    int count = constrain(config.ledCount, MIN_LED_COUNT, NUM_LEDS);

    // Decide when the next shooting star appears
    if (demo == EFFECT_SHOOTING) {
        if (!meteorActive() && now - demoStart >= demoMeteors * 3000UL) {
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
        glow = glowLevel(config, dusk);
    }

    bool moonOn = demo ? demo == EFFECT_FULLMOON
                       : night && fullMoon && (config.effectFlags & EFFECT_FULLMOON);

    // With nothing to animate, leave the plain clock
    if (!starsOn && !meteorActive() && !demo && glow <= 0 && !moonOn) {
        bool restored = drawing;
        if (drawing) {  // put the plain clock back
            drawing = false;
            clearStars();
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

    if (starsOn) drawStars(leds, clockFrame, config, count, now, demo != 0);
    if (meteorActive()) {
        const CRGB *sky = demo ? nullptr : clockFrame;  // a test has nothing to hide behind
        int peak = demo ? 220 : constrain((int)(400 * config.brightnessNight), 30, 255);
        drawMeteor(leds, sky, now, count, peak);
    }
    FastLED.show();
    return true;
}
