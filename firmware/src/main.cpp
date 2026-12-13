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
CRGB leds[190];
ConfigSettings config = {
    190, "#FF0000", "#00FF00", "#FFFFFF",
    1.0f, 0.1f, "internet", true,
    "", "", false, 23, 6,
    90.0f, false, "cw", 24.0f,
    51.5f, -0.1f, 0.0f
};

const char* setup_html = "<!DOCTYPE html><html><body><h2>WiFi Setup</h2><form method='POST' action='/save'>SSID:<br><input name='ssid'><br>Pass:<br><input name='password' type='password'><br><input type='submit' value='Save'></form></body></html>";

void setup() {
    Serial.begin(115200);
    preferences.begin("moonclock", false);
    preferences.getBytes("config", &config, sizeof(config));

    if (strlen(config.wifiSsid) > 0) {
        WiFi.begin(config.wifiSsid, config.wifiPassword);
        int retries = 0;
        while (WiFi.status() != WL_CONNECTED && retries < 15) { delay(500); Serial.print("."); retries++; }
    }

    if (WiFi.status() != WL_CONNECTED) {
        WiFi.mode(WIFI_AP);
        WiFi.softAP("MoonClock_Setup");
        dnsServer.start(53, "*", WiFi.softAPIP());
        server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", setup_html); });
        server.on("/save", HTTP_POST, [](AsyncWebServerRequest *r){
            if (r->hasParam("ssid", true) && r->hasParam("password", true)) {
                strncpy(config.wifiSsid, r->getParam("ssid", true)->value().c_str(), 32);
                strncpy(config.wifiPassword, r->getParam("password", true)->value().c_str(), 64);
                preferences.putBytes("config", &config, sizeof(config));
                r->send(200, "text/plain", "Saved. Rebooting...");
                rebootRequired = true;
            }
        });
    } else {
        server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send_P(200, "text/html", index_html); });
        server.on("/config", HTTP_GET, [](AsyncWebServerRequest *r){
            StaticJsonDocument<1024> doc;
            doc["ledCount"] = config.ledCount;
            doc["clockEnabled"] = config.clockEnabled;
            doc["moonArcAngleOffset"] = config.moonArcAngleOffset;
            doc["moonArcRotationEnabled"] = config.moonArcRotationEnabled;
            doc["moonArcRotationDirection"] = config.moonArcRotationDirection;
            doc["moonArcRotationPeriod"] = config.moonArcRotationPeriod;
            doc["brightnessDay"] = config.brightnessDay;
            doc["brightnessNight"] = config.brightnessNight;
            doc["colorHour"] = config.colorHour;
            doc["colorMinute"] = config.colorMinute;
            doc["colorMoonArc"] = config.colorMoonArc;
            doc["timerScheduleEnabled"] = config.timerScheduleEnabled;
            doc["timerOffHour"] = config.timerOffHour;
            doc["timerOnHour"] = config.timerOnHour;
            String out; serializeJson(doc, out); r->send(200, "application/json", out);
        });
        server.on("/update", HTTP_POST, [](AsyncWebServerRequest *r){}, NULL, [](AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total){
            if (index == 0) {
                StaticJsonDocument<1024> doc; deserializeJson(doc, (const char*)data, len);
                if (doc.containsKey("ledCount")) config.ledCount = doc["ledCount"];
                if (doc.containsKey("clockEnabled")) config.clockEnabled = doc["clockEnabled"];
                if (doc.containsKey("moonArcAngleOffset")) config.moonArcAngleOffset = doc["moonArcAngleOffset"];
                if (doc.containsKey("moonArcRotationEnabled")) config.moonArcRotationEnabled = doc["moonArcRotationEnabled"];
                if (doc.containsKey("moonArcRotationDirection")) strncpy(config.moonArcRotationDirection, doc["moonArcRotationDirection"], sizeof(config.moonArcRotationDirection));
                if (doc.containsKey("moonArcRotationPeriod")) config.moonArcRotationPeriod = doc["moonArcRotationPeriod"];
                if (doc.containsKey("brightnessDay")) config.brightnessDay = doc["brightnessDay"];
                if (doc.containsKey("brightnessNight")) config.brightnessNight = doc["brightnessNight"];
                if (doc.containsKey("colorHour")) strncpy(config.colorHour, doc["colorHour"], 8);
                if (doc.containsKey("colorMinute")) strncpy(config.colorMinute, doc["colorMinute"], 8);
                if (doc.containsKey("colorMoonArc")) strncpy(config.colorMoonArc, doc["colorMoonArc"], 8);
                if (doc.containsKey("timerScheduleEnabled")) config.timerScheduleEnabled = doc["timerScheduleEnabled"];
                if (doc.containsKey("timerOffHour")) config.timerOffHour = doc["timerOffHour"];
                if (doc.containsKey("timerOnHour")) config.timerOnHour = doc["timerOnHour"];
                preferences.putBytes("config", &config, sizeof(config)); r->send(200, "text/plain", "OK");
            }
        });
    }
    FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, config.ledCount);
    server.begin();
}

void loop() {
    if (rebootRequired) { delay(1000); ESP.restart(); }
    if (WiFi.status() != WL_CONNECTED) dnsServer.processNextRequest();
    float mp = 0.5f; RGBColor buffer[190];
    float br = calculateCurrentBrightness(12, 0, config);
    generateLEDStripBuffer(12, 0, mp, buffer, config.ledCount, config);
    for(int i=0; i<config.ledCount; i++) leds[i] = CRGB((uint8_t)(buffer[i].r*br), (uint8_t)(buffer[i].g*br), (uint8_t)(buffer[i].b*br));
    FastLED.show(); delay(1000);
}
    