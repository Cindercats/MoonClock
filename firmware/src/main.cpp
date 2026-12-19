#include <FastLED.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
// CHANGED: added for real time (time.h) and fmod (math.h)
#include <time.h>
#include <math.h>
#include "Config.h"
#include "Network.h"
#include "Engine.h"
#include "Effects.h"  // CHANGED: animated effects
#include "Weather.h"  // CHANGED: time zone lookup

#define LED_PIN 4
#define NUM_LEDS 198
// CHANGED: raised from 64 so the hands are brighter (the moon is scaled in Engine.cpp)
#define BRIGHTNESS 128


CRGB leds[NUM_LEDS];
CRGB clockFrame[NUM_LEDS];  // CHANGED: the clock without any effects
ConfigSettings config;
RGBColor ledBuffer[198];

extern AsyncWebServer server;
extern bool shouldRestart;
extern volatile bool factoryReset;  // CHANGED
// CHANGED: set by the web server when settings are saved
extern volatile bool shouldRedraw;

// CHANGED: how long the IP number stays on screen, in milliseconds
#define IP_DISPLAY_MS 5000

// CHANGED: on/off state. The ring is dark when off, but Wi-Fi and the web page keep running
volatile bool clockPower = true;
volatile int powerRequest = -1;   // set by the web page: 0 = off, 1 = on, -1 = nothing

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
// CHANGED: shows a clock frame with any effect (glow, stars...) drawn on top
void showWithEffects(const CRGB *base) {
    if (!updateEffects(leds, base, config, true)) {
        memcpy(leds, base, NUM_LEDS * sizeof(CRGB));
        FastLED.show();
    }
}

// CHANGED: fades the clock from what it shows now to a new frame. It works on
// the clock alone and puts the effects back on top of every step, so a glow or
// shimmer no longer disappears while the minute changes
void fadeTo(const CRGB *target, int durationMs) {
    static CRGB from[NUM_LEDS], mid[NUM_LEDS];
    memcpy(from, clockFrame, sizeof(from));
    const int STEPS = 10;
    for (int step = 1; step < STEPS; step++) {
        for (int i = 0; i < NUM_LEDS; i++) {
            mid[i] = blend(from[i], target[i], step * 255 / STEPS);
        }
        showWithEffects(mid);
        delay(durationMs / STEPS);
    }
    memcpy(clockFrame, target, sizeof(from));
    showWithEffects(clockFrame);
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
    memcpy(target, clockFrame, sizeof(target));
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
    memcpy(clockFrame, target, sizeof(clockFrame));  // CHANGED: remember for effects
    lastShown = total;
    // CHANGED: report that the clock was drawn
    return true;
}

void updateStatusLight() {
    unsigned long now = millis();
    bool connected = (WiFi.status() == WL_CONNECTED);
    // CHANGED: amber also flashes while the setup network is running
    bool inAP = (WiFi.getMode() == WIFI_AP) || (WiFi.status() == WL_NO_SSID_AVAIL);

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

// CHANGED: decides each second whether the clock should be on. The schedule is
// followed, and the web page's button overrides it until the schedule next changes
void updatePower(unsigned long now) {
    static unsigned long last = 0;
    static int overrideState = -1;    // -1 = follow the schedule
    static bool overrideBase = true;  // what the schedule said when the button was used
    if (now - last < 1000) return;
    last = now;

    bool scheduled = true;
    struct tm t = {};
    if (config.operatingEnabled && getLocalTime(&t, 10)) {
        int minutes = t.tm_hour * 60 + t.tm_min;
        int on = config.onMinutes, off = config.offMinutes;
        if (on != off) {
            scheduled = (on < off) ? (minutes >= on && minutes < off) : (minutes >= on || minutes < off);
        }
    }

    int request = powerRequest;
    if (request >= 0) {
        powerRequest = -1;
        overrideState = request;
        overrideBase = scheduled;
    }
    if (overrideState >= 0 && scheduled != overrideBase) overrideState = -1;  // schedule took over again

    bool wantOn = (overrideState >= 0) ? (overrideState == 1) : scheduled;
    if (wantOn != clockPower) {
        clockPower = wantOn;
        if (!wantOn) {
            setTimer(0);                                  // stop any timer
            FastLED.clear();
            memset(clockFrame, 0, sizeof(clockFrame));    // so it fades in when switched on
        } else {
            shouldRedraw = true;
        }
    }
    if (!clockPower) FastLED.show();  // keeps the ring dark
}

// CHANGED: builds the standard time zone text for a fixed offset. In this format the
// sign is reversed, so one hour east of UTC is "UTC-1:00"
void makeTimezone(int offsetMinutes, char *out, size_t size) {
    int minutes = abs(offsetMinutes);
    snprintf(out, size, "UTC%s%d:%02d", offsetMinutes >= 0 ? "-" : "+", minutes / 60, minutes % 60);
}

// CHANGED: keeps every local time in step with the chosen location, including
// summer time. The offset is looked up every 15 minutes and remembered, so it
// also survives a restart with no internet
void updateTimezone() {
    static unsigned long last = 0;
    if (millis() - last < 2000) return;
    last = millis();

    int offset;
    if (!weatherTimezone(offset) || offset == config.tzOffsetMinutes) return;
    config.tzOffsetMinutes = offset;
    char tz[24];
    makeTimezone(offset, tz, sizeof(tz));
    setenv("TZ", tz, 1);
    tzset();
    saveConfig(config);
    shouldRedraw = true;  // redraw with the new local time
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
    // CHANGED: the time zone starts from the last one stored and is then kept
    // up to date from the chosen location (see updateTimezone)
    char tz[24];
    makeTimezone(config.tzOffsetMinutes, tz, sizeof(tz));
    configTzTime(tz, "pool.ntp.org", "time.nist.gov");  // start NTP sync
    initWebServer(config);
    startWeather(config);  // also looks up the time zone for the chosen location

    statusStartTime = millis();
}

void loop() {
    updateStatusLight();
    updateTimezone();  // CHANGED

    // CHANGED: factory reset from the web page
    if (factoryReset) {
        factoryReset = false;
        delay(1000);  // lets the web page receive its reply
        eraseConfig();
        ESP.restart();
    }

    if (shouldRestart) {
        shouldRestart = false;
        delay(1000);
        ESP.restart();
    }

    // CHANGED: after 10 minutes in setup mode with nobody connected, try the
    // saved network again (for example after a power cut)
    if (WiFi.getMode() == WIFI_AP && strlen(config.wifiSsid) > 0 &&
        millis() > 600000UL && WiFi.softAPgetStationNum() == 0) {
        ESP.restart();
    }

    if (WiFi.status() == WL_CONNECTED &&
        statusSequenceStarted &&
        millis() - statusStartTime > IP_DISPLAY_MS) {  // CHANGED: uses the same setting
        // CHANGED: stay dark while switched off
        updatePower(millis());
        if (!clockPower) return;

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
            if (shouldRedraw && !ringBusy()) {  // CHANGED: wait for timer or celebration
                shouldRedraw = false;
                lastRender = 0;
            }

            // Redraw when the minute changes, or at least every 60 seconds
            // CHANGED: don't draw the clock over a timer or celebration
            if (!ringBusy() && (lastRender == 0 || minute != lastMinute || now - lastRender >= 60000)) {
                if (renderMoonClock()) {
                    lastRender = now;
                    lastMinute = minute;
                }
            } else {
                // CHANGED: re-send the frame every second to clear any data glitch
                FastLED.show();
            }
        }

        // CHANGED: animate the effects on top of the clock
        if (lastRender != 0) updateEffects(leds, clockFrame, config);
    }
}