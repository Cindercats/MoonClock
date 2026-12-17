#include <FastLED.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
// CHANGED: added for real time (time.h) and fmod (math.h)
#include <time.h>
#include <math.h>
#include "Config.h"
#include "Network.h"
#include "Engine.h"

#define LED_PIN 4
#define NUM_LEDS 198
// CHANGED: raised from 64 so the hands are brighter (the moon is scaled in Engine.cpp)
#define BRIGHTNESS 128

// CHANGED: new time zone setting used for the internet time sync
// UK time, with automatic GMT/BST switching
#define TZ_INFO "GMT0BST,M3.5.0/1,M10.5.0"

CRGB leds[NUM_LEDS];
ConfigSettings config;
RGBColor ledBuffer[198];

extern AsyncWebServer server;
extern bool shouldRestart;
// CHANGED: set by the web server when settings are saved
extern volatile bool shouldRedraw;

// CHANGED: how long the IP number stays on screen, in milliseconds
#define IP_DISPLAY_MS 5000

// Status light state tracking
static unsigned long statusStartTime = 0;   // when status sequence began
static bool statusSequenceStarted = false;  // whether status tracking has started

void snakeTest() {
    // Light each LED in sequence white, then turn them all off
    for (int i = 0; i < NUM_LEDS; i++) {
        // CHANGED: half-level white keeps the test at its old brightness and current
        leds[i] = CRGB(128, 128, 128);
        FastLED.show();
        delay(15);
    }
    FastLED.clear();
    FastLED.show();
    delay(500);
}

// CHANGED: replaced the long, contradictory colour-order notes
// Swap channels to suit the strip's colour order (FastLED is set to RGB)
CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b) {
    return CRGB(g, r, b);
}

// CHANGED: shows the last number of the IP address as three groups of LEDs
// (hundreds = red, tens = green, units = blue). A zero is one dim white LED
void showIpNumber() {
    int number = WiFi.localIP()[3];
    int digits[3] = { number / 100, (number / 10) % 10, number % 10 };
    CRGB colours[3] = { remapColorWW(128, 0, 0), remapColorWW(0, 128, 0), remapColorWW(0, 0, 128) };
    // CHANGED: wider group gap, so it differs from the single gap between LEDs
    const int GAP = 5;  // unlit LEDs between groups

    // CHANGED: work out the total width so the number can be centred
    int width = 2 * GAP;
    for (int d = 0; d < 3; d++) width += 2 * max(digits[d], 1) - 1;

    FastLED.clear();
    int pos = NUM_LEDS / 2 - width / 2;  // CHANGED: centred on the middle of the strip
    for (int d = 0; d < 3; d++) {
        if (digits[d] == 0) {
            leds[pos++] = remapColorWW(20, 20, 20);
        } else {
            // CHANGED: one unlit LED between each lit one
            for (int i = 0; i < digits[d]; i++) {
                leds[pos] = colours[d];
                pos += 2;
            }
            pos--;  // no padding after the last LED in a group
        }
        pos += GAP;
    }
    FastLED.show();
}

// CHANGED: new function, replaces the fixed 0.5 phase
// Moon phase from 0 to 1: 0 = new, 0.5 = full
float calculateMoonPhase(time_t now) {
    const double KNOWN_NEW_MOON = 947182440.0;  // 6 Jan 2000, 18:14 UTC
    const double LUNAR_MONTH = 29.530588853 * 86400.0;  // seconds
    double phase = fmod((double)now - KNOWN_NEW_MOON, LUNAR_MONTH) / LUNAR_MONTH;
    return (float)phase;
}

// CHANGED: new function, fades the strip from what it shows now to a new frame
void fadeTo(const CRGB *target, int durationMs) {
    static CRGB from[NUM_LEDS];
    memcpy(from, leds, sizeof(from));
    const int STEPS = 10;
    for (int step = 1; step < STEPS; step++) {
        for (int i = 0; i < NUM_LEDS; i++) {
            leds[i] = blend(from[i], target[i], step * 255 / STEPS);
        }
        FastLED.show();
        delay(durationMs / STEPS);
    }
    memcpy(leds, target, sizeof(from));
    FastLED.show();
}

// CHANGED: returns true/false so the loop knows whether to retry
// Returns false if it needs the real time and NTP hasn't synced yet
bool renderMoonClock() {
    // CHANGED: read the real time, and skip drawing if it is needed but not synced
    struct tm timeInfo = {};
    bool synced = getLocalTime(&timeInfo, 10);

    if (!synced && (!config.useManualTime || !config.useManualMoonPhase)) {
        return false;
    }

    // CHANGED: real time replaces the fixed 12:00; manual time still overrides
    int displayHour = config.useManualTime ? config.testHour : timeInfo.tm_hour;
    int displayMinute = config.useManualTime ? config.testMinute : timeInfo.tm_min;

    // CHANGED: calculated phase unless manual phase is on
    float moonPhase = config.useManualMoonPhase ? config.moonPhase
                                                : calculateMoonPhase(time(nullptr));

    ConfigSettings renderCfg = config;
    renderCfg.clockEnabled = config.displayTime;

    float br = calculateCurrentBrightness(displayHour, displayMinute, config);

    // CHANGED: sweep if time has moved on by one minute, otherwise just fade
    static int lastShown = -1;  // minutes after midnight
    int total = displayHour * 60 + displayMinute;
    bool sweep = lastShown >= 0 && (total - lastShown + 1440) % 1440 == 1;
    int frames = sweep ? 8 : 1;

    static CRGB target[NUM_LEDS];
    memcpy(target, leds, sizeof(target));
    for (int f = 1; f <= frames; f++) {
        float t = sweep ? lastShown + (float)f / frames : total;
        generateLEDStripBuffer(((int)t / 60) % 24, fmod(t, 60.0f), moonPhase,
                               ledBuffer, min(config.ledCount, NUM_LEDS), renderCfg);
        for (int i = 0; i < config.ledCount && i < NUM_LEDS; i++) {
            CRGB c = remapColorWW(ledBuffer[i].r, ledBuffer[i].g, ledBuffer[i].b);
            target[i] = CRGB(c.r * br, c.g * br, c.b * br);
        }
        fadeTo(target, sweep ? 160 : 600);  // milliseconds per frame
    }
    lastShown = total;
    // CHANGED: report that the clock was drawn
    return true;
}

void updateStatusLight() {
    unsigned long now = millis();
    bool connected = (WiFi.status() == WL_CONNECTED);
    bool inAP = (WiFi.status() == WL_NO_SSID_AVAIL);

    // CHANGED: true while the IP number is on screen
    static bool ipShowing = false;

    if (connected) {
        if (!statusSequenceStarted) {
            statusSequenceStarted = true;
            statusStartTime = now;
            // CHANGED: show the IP number instead of the green light
            showIpNumber();
            ipShowing = true;
        }
        if (ipShowing && now - statusStartTime > IP_DISPLAY_MS) {
            // CHANGED: clear the number and ask for the clock to be redrawn
            ipShowing = false;
            FastLED.clear();
            FastLED.show();
            shouldRedraw = true;
        }
        return;
    } else if (inAP) {
        static unsigned long lastAmberToggle = 0;
        if (now - lastAmberToggle > 200) {
            lastAmberToggle = now;
            static bool amberState = true;
            amberState = !amberState;
            // CHANGED: amber now goes through the colour remap
            leds[0] = amberState ? remapColorWW(255, 165, 0) : CRGB::Black;
            FastLED.show();
        }
        statusSequenceStarted = false;
    } else {
        static unsigned long lastConnectToggle = 0;
        if (now - lastConnectToggle > 200) {
            lastConnectToggle = now;
            static bool greenState = true;
            greenState = !greenState;
            // CHANGED: blinking green now goes through the colour remap
            leds[0] = greenState ? remapColorWW(0, 128, 0) : CRGB::Black;
            FastLED.show();
        }
        statusSequenceStarted = false;
    }
}

void setup() {
    Serial.begin(115200);
    loadConfig(config);

    // Use RGB template (standard) and remap colors in software
    FastLED.addLeds<WS2812B, LED_PIN, RGB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    // CHANGED: dithering needs constant refreshes, so turn it off
    FastLED.setDither(DISABLE_DITHER);
    FastLED.clear();
    FastLED.show();

    snakeTest();

    initWiFi(config);
    // CHANGED: start syncing the time from internet (NTP) servers
    configTzTime(TZ_INFO, "pool.ntp.org", "time.nist.gov");  // start NTP sync
    initWebServer(config);

    statusStartTime = millis();
}

void loop() {
    updateStatusLight();

    if (shouldRestart) {
        shouldRestart = false;
        delay(1000);
        ESP.restart();
    }

    if (WiFi.status() == WL_CONNECTED &&
        statusSequenceStarted &&
        millis() - statusStartTime > IP_DISPLAY_MS) {  // CHANGED: uses the same setting
        // CHANGED: check every second and redraw when the minute changes
        static unsigned long lastCheck = 0;
        static unsigned long lastRender = 0;
        static int lastMinute = -1;
        unsigned long now = millis();

        if (now - lastCheck >= 1000) {
            lastCheck = now;
            struct tm t = {};
            int minute = getLocalTime(&t, 10) ? t.tm_min : -1;

            // CHANGED: also redraw after a save
            if (shouldRedraw) {
                shouldRedraw = false;
                lastRender = 0;
            }

            // Redraw when the minute changes, or at least every 60 seconds
            if (lastRender == 0 || minute != lastMinute || now - lastRender >= 60000) {
                if (renderMoonClock()) {
                    lastRender = now;
                    lastMinute = minute;
                }
            } else {
                // CHANGED: re-send the frame every second to clear any data glitch
                FastLED.show();
            }
        }
    }
}