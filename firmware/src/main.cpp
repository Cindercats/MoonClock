#include <Arduino.h>
#include <FastLED.h>
#include "Engine.h"
#include "Config.h"

// Global Variables
CRGB leds[190]; // Max planned LEDs
ConfigSettings config = {
    190, "#FF0000", "#00FF00", "#FFFFFF",
    1.0f, 0.1f, "internet", true,
    "", "", false, 23, 6,
    90.0f, false, "cw", 24.0f,
    51.5f, -0.1f, 0.0f
};

void setup() {
    Serial.begin(115200);
    FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, config.ledCount);
    FastLED.setBrightness(255);
    Serial.println("MoonClock Firmware Initializing...");
}

void loop() {
    // Dummy time values for initialization proof
    static int h = 12, m = 0;
    float mp = 0.5f;
    
    // Render calculations
    RGBColor buffer[config.ledCount];
    float brightness = calculateCurrentBrightness(h, m, config);
    generateLEDStripBuffer(h, m, mp, buffer, config.ledCount, config);

    // Sync to FastLED Strip
    for(int i = 0; i < config.ledCount; i++) {
        leds[i] = CRGB((uint8_t)(buffer[i].r * brightness), 
                       (uint8_t)(buffer[i].g * brightness), 
                       (uint8_t)(buffer[i].b * brightness));
    }
    
    FastLED.show();
    delay(1000);
}