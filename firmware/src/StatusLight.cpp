#include <WiFi.h>
#include "ClockParts.h"
#include "Version.h"

// Status light state tracking
static unsigned long statusStartTime = 0;   // when status sequence began
static bool statusSequenceStarted = false;  // whether status tracking has started

void statusLightStart() { statusStartTime = millis(); }

bool statusNumberDone() {
    return statusSequenceStarted && millis() - statusStartTime > IP_DISPLAY_MS;
}

#if TEST_UPDATE_BUILD
// The TEST UPDATE start-up: a green snake running anticlockwise, then two green
// blinks. The normal start-up is a white snake the other way round, so seeing this
// one proves the Wi-Fi update installed the new program.
void snakeTest() {
    for (int i = NUM_LEDS - 1; i >= 0; i--) {
        leds[i] = remapColorWW(0, 128, 0);
        FastLED.show();
        delay(10);
    }
    for (int blink = 0; blink < 2; blink++) {
        FastLED.clear();
        FastLED.show();
        delay(250);
        fill_solid(leds, NUM_LEDS, remapColorWW(0, 128, 0));
        FastLED.show();
        delay(250);
    }
    FastLED.clear();
    FastLED.show();
    delay(500);
}
#else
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
#endif

// CHANGED: shows the last number of the IP address as three groups of LEDs
// (hundreds = red, tens = green, units = blue). A zero is one dim white LED
static void showIpNumber() {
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
