#include <Arduino.h>
#include <FastLED.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "Engine.h"
#include "Config.h"

AsyncWebServer server(80);
Preferences preferences;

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
    preferences.begin("moonclock", false);
    // Load saved settings if they exist
    preferences.getBytes("config", &config, sizeof(config));

    FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, config.ledCount);
    FastLED.setBrightness(255);
    Serial.println("MoonClock Firmware Initializing...");

    // Setup Wi-Fi (Captive Portal logic to be added next)
    // Setup Web Routes
    server.on("/config", HTTP_GET, [](AsyncWebServerRequest *request) {
        StaticJsonDocument<512> doc;
        doc["ledCount"] = config.ledCount;
        doc["clockEnabled"] = config.clockEnabled;
        doc["timerScheduleEnabled"] = config.timerScheduleEnabled;
        String output;
        serializeJson(doc, output);
        request->send(200, "application/json", output);
    });

    server.on("/update", HTTP_POST, [](AsyncWebServerRequest *request) {
        if (request->hasParam("plain", true)) {
            StaticJsonDocument<512> doc;
            deserializeJson(doc, request->getParam("plain", true)->value());
            config.ledCount = doc["ledCount"];
            config.clockEnabled = doc["clockEnabled"];
            config.timerScheduleEnabled = doc["timerScheduleEnabled"];
            preferences.putBytes("config", &config, sizeof(config));
            request->send(200, "text/plain", "OK");
        }
    });

    server.begin();
    Serial.println("Web Server Started");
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