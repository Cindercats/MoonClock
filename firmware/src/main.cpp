#include <FastLED.h>
#include <WiFi.h>
#include <time.h>
#include "ClockParts.h"
#include "ClockInbox.h"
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
bool shouldRedraw = false;
Inbox<TaskLock> inbox;      // settings and requests from the web server

// Collects what the web server has left since the last time round. This is the only place
// the settings change while the clock is running
static void collectInbox() {
    Requests requests;
    if (inbox.collect(config, requests)) {
        saveConfig(config);
        shouldRedraw = true;
    }
    if (requests.asked[ASK_POWER]) requestPower(requests.value[ASK_POWER] != 0);
    if (requests.asked[ASK_TIMER]) setTimer(requests.value[ASK_TIMER]);
    if (requests.asked[ASK_TEST]) requestEffectTest((int)requests.value[ASK_TEST]);

    ClockStatus status;
    status.on = clockPower;
    status.timerLeft = timerRemaining();
    inbox.publish(status);

    // Both come after the settings have been saved
    if (requests.asked[ASK_RESET] || requests.asked[ASK_RESTART]) {
        bool reset = requests.asked[ASK_RESET];
        delay(1000);  // lets the web page receive its reply
        if (inbox.collect(config, requests)) saveConfig(config);  // anything saved in that second
        if (reset || requests.asked[ASK_RESET]) eraseConfig();
        ESP.restart();
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println("Moon Clock " MOONCLOCK_BUILD_NAME);
    loadConfig(config);
    inbox.begin(config);

    // Use RGB template (standard) and remap colors in software
    FastLED.addLeds<WS2812B, LED_PIN, RGB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    // Dithering needs constant refreshes, so turn it off
    FastLED.setDither(DISABLE_DITHER);
    FastLED.clear();
    FastLED.show();

    snakeTest();

    initWiFi(config);
    // The time comes from internet (NTP) servers. The time zone starts from the last one
    // stored and is then kept up to date from the chosen location (see updateTimezone)
    char tz[24];
    makeTimezone(config.tzOffsetMinutes, tz, sizeof(tz));
    configTzTime(tz, "pool.ntp.org", "time.nist.gov");
    initWebServer();
    startWeather();  // also looks up the time zone for the chosen location
    startPaganDates();     // collects the solstice and equinox dates
}

void loop() {
    updateStatusLight();
    updateTimezone();
    collectInbox();

    // After 10 minutes in setup mode with nobody connected, try the
    // saved network again (for example after a power cut)
    if (WiFi.getMode() == WIFI_AP && strlen(config.wifiSsid) > 0 &&
        millis() > 600000UL && WiFi.softAPgetStationNum() == 0) {
        ESP.restart();
    }

    // Wi-Fi is needed to find out the time, but not to keep it: once the clock has been
    // drawn it carries on through a dropout
    if (clockMayDraw()) {
        // Stay dark while switched off
        updatePower(millis());
        if (!clockPower) return;

        // Check every second and redraw when the minute changes
        static unsigned long lastCheck = 0;
        static unsigned long lastRender = 0;
        static int lastMinute = -1;
        unsigned long now = millis();

        if (now - lastCheck >= 1000) {
            lastCheck = now;
            struct tm t = {};
            int minute = getLocalTime(&t, 10) ? t.tm_min : -1;

            // Redraw after a save, once any timer or celebration has finished
            if (shouldRedraw && !ringBusy()) {
                shouldRedraw = false;
                lastRender = 0;
            }

            // Redraw when the minute changes, or at least every 60 seconds, but never over
            // a timer or celebration
            if (!ringBusy() && (lastRender == 0 || minute != lastMinute || now - lastRender >= 60000)) {
                if (startClockChange(now)) {
                    clockWasDrawn();
                    lastRender = now;
                    lastMinute = minute;
                }
            } else {
                // Re-send the frame every second to clear any data glitch
                FastLED.show();
            }
        }

        updateClockChange(millis());  // moves the hands a little, if they are moving

        // Animate the effects on top of the clock. A timer can be asked for before the clock
        // has been drawn. It has to be let through here, because the clock waits for it to finish
        if (lastRender != 0 || ringBusy()) updateEffects(leds, clockFrame, config);
    }
}
