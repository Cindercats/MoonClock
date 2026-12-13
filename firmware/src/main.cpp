#include <Arduino.h>
#include <FastLED.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFi.h>
#include <DNSServer.h>
#include "Engine.h"
#include "Config.h"
AsyncWebServer server(80);
DNSServer dnsServer;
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

const char* setup_html =
"<!DOCTYPE html><html><head><title>MoonClock Setup</title></head><body>"
"<h2>WiFi Configuration</h2>"
"<form method='POST' action='/save'>"
"SSID:<br><input type='text' name='ssid'><br>"
"Password:<br><input type='password' name='password'><br><br>"
"<input type='submit' value='Save'>"
"</form></body></html>";

void setup() {
    Serial.begin(115200);

    // Initialize Preferences
    preferences.begin("moonclock", false);
    // Load saved settings if they exist
    preferences.getBytes("config", &config, sizeof(config));

    // Attempt connection with saved WiFi
    if (strlen(config.wifiSsid) > 0) {
        WiFi.begin(config.wifiSsid, config.wifiPassword);
        int retries = 0;
        while (WiFi.status() != WL_CONNECTED && retries < 15) {
            delay(500);
            Serial.print(".");
            retries++;
        }
    }

    // If connection failed or no credentials, start Captive Portal SoftAP
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi connection failed. Starting Access Point...");
        WiFi.mode(WIFI_AP);
        WiFi.softAP("MoonClock_Setup");

        // Redirect all DNS requests to the ESP32 IP address (192.168.4.1)
        dnsServer.start(53, "*", WiFi.softAPIP());

        server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
            request->send(200, "text/html", setup_html);
        });

        server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request) {
            if (request->hasParam("ssid", true) && request->hasParam("password", true)) {
                String s = request->getParam("ssid", true)->value();
                String p = request->getParam("password", true)->value();
                strncpy(config.wifiSsid, s.c_str(), sizeof(config.wifiSsid));
                strncpy(config.wifiPassword, p.c_str(), sizeof(config.wifiPassword));
            preferences.putBytes("config", &config, sizeof(config));
                request->send(200, "text/html", "Settings saved! Restarting clock...");
    delay(1000);
                ESP.restart();
            } else {
                request->send(400, "text/plain", "Invalid Input");
}
        });
    } else {
        Serial.print("Connected successfully! IP: ");
        Serial.println(WiFi.localIP());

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
    }

    // 2. Hardware Setup
    FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, config.ledCount);
    FastLED.setBrightness(255);
    Serial.println("MoonClock Firmware Initializing...");

    server.begin();
    Serial.println("Web Server Started");
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        dnsServer.processNextRequest();
    }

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
