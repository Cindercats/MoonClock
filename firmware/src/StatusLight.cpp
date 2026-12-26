#include <WiFi.h>
#include "ClockParts.h"
#include "Version.h"
#include "WifiStatus.h"
#include "TimeUtil.h"

static WifiStatus wifiStatus;           // decides what the ring shows (WifiStatus.h)
static RingView view = VIEW_WAITING;

bool clockMayDraw() { return view == VIEW_CLOCK; }
void clockWasDrawn() { wifiStatus.clockDrawn = true; }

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
    // centred on the top of the ring. The widest number, 199, takes 45 LEDs
    const int count = constrain(config.ledCount, MIN_LED_COUNT, NUM_LEDS);
    int pos = count / 2 - width / 2;
    for (int d = 0; d < 3; d++) {
        if (digits[d] == 0) {
            leds[ringIndex(pos++, count)] = remapColorWW(20, 20, 20);
        } else {
            // CHANGED: one unlit LED between each lit one
            for (int i = 0; i < digits[d]; i++) {
                leds[ringIndex(pos, count)] = colours[d];
                pos += 2;
            }
            pos--;  // no padding after the last LED in a group
        }
        pos += GAP;
    }
    FastLED.show();
}

// The Wi-Fi library reconnects by itself after most dropouts, but not all. This tries
// again every minute, so a clock that carries on running does not stay offline.
static void keepTrying(bool connected, unsigned long now) {
    static unsigned long lastTry = 0;
    if (connected || !wifiStatus.clockDrawn || WiFi.getMode() != WIFI_STA) {
        lastTry = now;
    } else if (now - lastTry >= 60000UL) {
        lastTry = now;
        WiFi.reconnect();
    }
}

void updateStatusLight() {
    unsigned long now = millis();
    bool connected = (WiFi.status() == WL_CONNECTED);
    keepTrying(connected, now);

    RingView before = view;
    view = wifiStatus.update(connected, connected ? WiFi.localIP()[3] : -1, now, IP_DISPLAY_MS);
    if (view == VIEW_NUMBER && before != VIEW_NUMBER) showIpNumber();
    if (view == VIEW_CLOCK && before == VIEW_NUMBER) {
        // clear the number and ask for the clock to be redrawn
        FastLED.clear();
        FastLED.show();
        shouldRedraw = true;
    }
    if (view != VIEW_WAITING) return;

    // Flash the first LED: amber in setup mode or if the network cannot be found, green
    // while joining it
    static unsigned long lastToggle = 0;
    static bool lit = true;
    if (now - lastToggle > 200) {
        lastToggle = now;
        lit = !lit;
        bool amber = (WiFi.getMode() == WIFI_AP) || (WiFi.status() == WL_NO_SSID_AVAIL);
        leds[0] = !lit ? CRGB(CRGB::Black) : amber ? remapColorWW(255, 165, 0) : remapColorWW(0, 128, 0);
        FastLED.show();
    }
}
