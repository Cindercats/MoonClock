#include <FastLED.h>

#define LED_PIN 4
#define LED_COUNT 198
#define LED_BRIGHTNESS 64

CRGB leds[LED_COUNT];
void setup() {
    delay(500);
    FastLED.addLeds<WS2812B, LED_PIN, RGB>(leds, LED_COUNT);
    FastLED.setBrightness(LED_BRIGHTNESS);

    // Start with the complete strip off.
    fill_solid(leds, LED_COUNT, CRGB::Black);
    FastLED.show();

    // Light each LED in sequence and leave it on.
    for (int index = 0; index < LED_COUNT; index++) {
        leds[index] = CRGB::White;
    FastLED.show();
        delay(100);
}

    // Replace the sequence with a stable counting pattern.
    for (int index = 0; index < LED_COUNT; index++) {
        leds[index] = ((index + 1) % 5 == 0)
            ? CRGB::Blue
            : CRGB::White;
    }
    FastLED.show();
}

void loop() {
    // Intentionally empty: the LEDs are written once and held.
}

