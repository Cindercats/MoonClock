#include <Arduino.h>
#include <FastLED.h>

#define LED_PIN     4
#define NUM_LEDS    200
#define BRIGHTNESS  50

CRGB leds[NUM_LEDS];

void setup() {
    Serial.begin(115200);
    FastLED.addLeds<WS2812B, LED_PIN, RGB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.clear();
    FastLED.show();
    Serial.println("Starting LED Mapping Sequence...");
}

void loop() {
    for(int i = 0; i < NUM_LEDS; i++) {
        if ((i + 1) % 5 == 0) {
            leds[i] = CRGB::Blue;
        } else {
            leds[i] = CRGB::White;
        }
        FastLED.show();
        Serial.print("LED: "); Serial.println(i + 1);
        delay(500);
    }
    delay(10000);
    FastLED.clear();
    FastLED.show();
}