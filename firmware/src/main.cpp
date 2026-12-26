#include <FastLED.h>
#include <WiFi.h>
#include <time.h>
#include "ClockParts.h"
#include "Network.h"
#include "Version.h"
#include "Effects.h"
#include "Weather.h"
#include "PaganDates.h"
#include "TimeUtil.h"

CRGB leds[NUM_LEDS];
CRGB clockFrame[NUM_LEDS];  // the clock without any effects
ConfigSettings config;
RGBColor ledBuffer[NUM_LEDS];

void setup() {
    Serial.begin(115200);
    Serial.println("Moon Clock " MOONCLOCK_BUILD_NAME);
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
    startPaganDates();     // collects the solstice and equinox dates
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

    // Wi-Fi is needed to find out the time, but not to keep it: once the clock has been
    // drawn it carries on through a dropout
    if (clockMayDraw()) {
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
                    clockWasDrawn();
                    lastRender = now;
                    lastMinute = minute;
                }
            } else {
                // CHANGED: re-send the frame every second to clear any data glitch
                FastLED.show();
            }
        }

        // CHANGED: animate the effects on top of the clock
        // A timer can be asked for before the clock has been drawn. It has to be let
        // through here, because the clock waits for it to finish
        if (lastRender != 0 || ringBusy()) updateEffects(leds, clockFrame, config);
    }
}
