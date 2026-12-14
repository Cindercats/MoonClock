#include <Arduino.h>
#include <FastLED.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFi.h>
#include <DNSServer.h>
#include "Engine.h"
#include "Config.h"
#include "WebInterface.h"

AsyncWebServer server(80);
DNSServer dnsServer;
Preferences preferences;

bool rebootRequired = false;
bool triggerFlash = false;
CRGB leds[190];
ConfigSettings config;

void runFlashAnimation() { fill_solid(leds, config.ledCount, CRGB::White); FastLED.show(); delay(200); FastLED.clear(); FastLED.show(); }

void setup() {
    Serial.begin(115200);
    preferences.begin("moonclock", false);
    preferences.getBytes("config", &config, sizeof(config));

    if (strlen(config.wifiSsid) > 0) {
        WiFi.begin(config.wifiSsid, config.wifiPassword);
        for(int i=0; i<15 && WiFi.status()!=WL_CONNECTED; i++) delay(500);
    }

    if (WiFi.status() != WL_CONNECTED) {
        WiFi.mode(WIFI_AP); WiFi.softAP("MoonClock_Setup"); dnsServer.start(53, "*", WiFi.softAPIP());
        server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", "Setup Portal"); });
    } else {
        server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send_P(200, "text/html", index_html); });
        server.on("/config", HTTP_GET, [&](AsyncWebServerRequest *r){
            StaticJsonDocument<1024> doc;
            doc["ledCount"] = config.ledCount; doc["clockEnabled"] = config.clockEnabled;
            doc["testHour"] = config.testHour; doc["testMinute"] = config.testMinute;
            doc["useManualTime"] = config.useManualTime;
            String out; serializeJson(doc, out); r->send(200, "application/json", out);
        });
        server.on("/update", HTTP_POST, [](AsyncWebServerRequest *r){}, NULL, [&](AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total){
            StaticJsonDocument<1024> doc; deserializeJson(doc, (const char*)data, len);
            int oldLeds = config.ledCount;
            if(doc.containsKey("ledCount")) config.ledCount = doc["ledCount"];
            if(doc.containsKey("testHour")) config.testHour = doc["testHour"];
            if(doc.containsKey("useManualTime")) config.useManualTime = doc["useManualTime"];
            preferences.putBytes("config", &config, sizeof(config));
            if(config.ledCount != oldLeds) ESP.restart(); else triggerFlash = true;
            r->send(200, "text/plain", "OK");
        });
    }
    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, config.ledCount);
    server.begin();
}

void loop() {
    if (rebootRequired) ESP.restart();
    if (triggerFlash) { runFlashAnimation(); triggerFlash = false; }
    if (WiFi.status() != WL_CONNECTED) dnsServer.processNextRequest();

    int h = 12, m = 0;
    if (config.useManualTime) {
        h = config.testHour;
        m = config.testMinute;
    }

    float mp = 0.5f;
    RGBColor buffer[190];
    float br = calculateCurrentBrightness(h, m, config);
    generateLEDStripBuffer(h, m, mp, buffer, config.ledCount, config);

    FastLED.clear();
    for(int i = 0; i < config.ledCount; i++) {
        leds[i] = CRGB((uint8_t)(buffer[i].r * br), (uint8_t)(buffer[i].g * br), (uint8_t)(buffer[i].b * br));
    }
    FastLED.show();
    delay(1000);
}       