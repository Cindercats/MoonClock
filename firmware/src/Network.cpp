#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
// CHANGED: needed to receive JSON sent by the web page
#include <AsyncJson.h>
#include <Preferences.h>
#include "Network.h"
#include "Engine.h"  // CHANGED: for today's day and night times
#include <math.h>
#include <time.h>
#include <stddef.h>  // CHANGED: for offsetof
#include "WebInterface.h"

AsyncWebServer server(80);
Preferences preferences;
bool shouldRestart = false;
// CHANGED: tells loop() to redraw the LEDs after a save
volatile bool shouldRedraw = false;

void initWiFi(ConfigSettings &config) {
    if (strlen(config.wifiSsid) > 0) {
        WiFi.begin(config.wifiSsid, config.wifiPassword);
        for (int i = 0; i < 10 && WiFi.status() != WL_CONNECTED; i++) delay(500);
    } else {
        WiFi.mode(WIFI_AP);
        WiFi.softAP("MoonClock_Setup");
    }
}

void loadConfig(ConfigSettings &config) {
    preferences.begin("moonclock", false);
    size_t len = preferences.getBytes("config", &config, sizeof(config));
    // CHANGED: settings saved by earlier versions are shorter, so keep them
    const size_t FIRST_SIZE = offsetof(ConfigSettings, useManualDayNight);
    const size_t SECOND_SIZE = offsetof(ConfigSettings, useManualArcAngle);
    if (len == FIRST_SIZE || len == SECOND_SIZE) {
        if (len == FIRST_SIZE) {
            config.useManualDayNight = false;
            config.dayStartMinutes = 6 * 60;
            config.nightStartMinutes = 18 * 60;
        }
        config.useManualArcAngle = false;
        saveConfig(config);
    } else if (len != sizeof(config)) {
        // CHANGED: defaults for the new settings
        config.useManualDayNight = false;
        config.dayStartMinutes = 6 * 60;
        config.nightStartMinutes = 18 * 60;
        config.useManualArcAngle = false;
        strcpy(config.wifiSsid, "");
        strcpy(config.wifiPassword, "");
        config.testHour = 12;
        config.testMinute = 0;
        config.useManualTime = false;
        strcpy(config.colorHour, "#FF0000");
        strcpy(config.colorMinute, "#00FF00");
        strcpy(config.colorMoon, "#FFFFFF");
        config.brightnessDay = 1.0f;
        config.brightnessNight = 0.1f;
        config.moonPhaseOffset = 0.0f;
        config.moonPhase = 0.5f;
        config.useManualMoonPhase = false;
        config.displayTime = true;
        config.clockEnabled = true;
        config.latitude = 51.5f;
        config.longitude = -0.1f;
        config.timezoneOffset = 0.0f;
        config.timerScheduleEnabled = false;
        config.timerOffHour = 0;
        config.timerOnHour = 23;
        config.moonArcAngleOffset = 0.0f;
        config.moonArcRotationEnabled = false;
        strcpy(config.moonArcRotationDirection, "cw");
        config.moonArcRotationPeriod = 24.0f;
        config.ledCount = 198;
        config.ringOffset = 8;
        strcpy(config.colorOrder, "brg");
        saveConfig(config);
    }
    preferences.end();
}

void saveConfig(ConfigSettings &config) {
    preferences.begin("moonclock", false);
    preferences.putBytes("config", &config, sizeof(config));
    preferences.end();
}

void initWebServer(ConfigSettings &config) {
    server.on("/", HTTP_GET, [](AsyncWebServerRequest * request) {
        request->send_P(200, "text/html", index_html);
    });

    // CHANGED: a JSON handler replaces the "plain" argument check, which never matched here
    AsyncCallbackJsonWebHandler *updateHandler = new AsyncCallbackJsonWebHandler("/update",
        [&config](AsyncWebServerRequest * request, JsonVariant & json) {
            // CHANGED: report an error instead of "ok" if the data is not valid
            if (!json.is<JsonObject>()) {
                request->send(400, "application/json", "{\"status\":\"bad request\"}");
                return;
            }
            JsonObject doc = json.as<JsonObject>();
            if (doc.containsKey("wifiSsid")) strlcpy(config.wifiSsid, doc["wifiSsid"], sizeof(config.wifiSsid));
            if (doc.containsKey("wifiPassword")) strlcpy(config.wifiPassword, doc["wifiPassword"], sizeof(config.wifiPassword));
            if (doc.containsKey("testHour")) config.testHour = doc["testHour"];
            if (doc.containsKey("testMinute")) config.testMinute = doc["testMinute"];
            if (doc.containsKey("useManualTime")) config.useManualTime = doc["useManualTime"];
            if (doc.containsKey("colorHour")) strlcpy(config.colorHour, doc["colorHour"], sizeof(config.colorHour));
            if (doc.containsKey("colorMinute")) strlcpy(config.colorMinute, doc["colorMinute"], sizeof(config.colorMinute));
            if (doc.containsKey("colorMoon")) strlcpy(config.colorMoon, doc["colorMoon"], sizeof(config.colorMoon));
            if (doc.containsKey("brightnessDay")) config.brightnessDay = doc["brightnessDay"];
            if (doc.containsKey("brightnessNight")) config.brightnessNight = doc["brightnessNight"];
            if (doc.containsKey("moonPhase")) config.moonPhase = doc["moonPhase"];
            if (doc.containsKey("useManualMoonPhase")) config.useManualMoonPhase = doc["useManualMoonPhase"];
            if (doc.containsKey("clockEnabled")) config.clockEnabled = doc["clockEnabled"];
            if (doc.containsKey("ledCount")) config.ledCount = doc["ledCount"];
            if (doc.containsKey("colorOrder")) strlcpy(config.colorOrder, doc["colorOrder"], sizeof(config.colorOrder));
            if (doc.containsKey("ringOffset")) config.ringOffset = doc["ringOffset"];
            if (doc.containsKey("displayTime")) config.displayTime = doc["displayTime"];
            // CHANGED: these two settings were sent by the page but ignored
            if (doc.containsKey("moonArcAngleOffset")) config.moonArcAngleOffset = doc["moonArcAngleOffset"];
            // CHANGED: keep the LED count within the size of the LED arrays
            config.ledCount = constrain(config.ledCount, 1, NUM_LEDS);
                // CHANGED: day/night and location settings
            // CHANGED: live or manual moon angle
            if (doc.containsKey("useManualArcAngle")) config.useManualArcAngle = doc["useManualArcAngle"];
            if (doc.containsKey("useManualDayNight")) config.useManualDayNight = doc["useManualDayNight"];
            if (doc["dayStartMinutes"].is<int>()) config.dayStartMinutes = constrain(doc["dayStartMinutes"].as<int>(), 0, 1439);
            if (doc["nightStartMinutes"].is<int>()) config.nightStartMinutes = constrain(doc["nightStartMinutes"].as<int>(), 0, 1439);
            if (doc["latitude"].is<float>()) config.latitude = constrain(doc["latitude"].as<float>(), -90.0f, 90.0f);
            if (doc["longitude"].is<float>()) config.longitude = constrain(doc["longitude"].as<float>(), -180.0f, 180.0f);
            saveConfig(config);
            shouldRedraw = true;  // CHANGED: update the LEDs straight away
            request->send(200, "application/json", "{\"status\":\"ok\"}");
        });
    server.addHandler(updateHandler);

    server.on("/config", HTTP_GET, [&config](AsyncWebServerRequest * request) {
        StaticJsonDocument<2048> doc;
        doc["wifiSsid"] = config.wifiSsid;
        doc["testHour"] = config.testHour;
        doc["testMinute"] = config.testMinute;
        doc["useManualTime"] = config.useManualTime;
        doc["colorHour"] = config.colorHour;
        doc["colorMinute"] = config.colorMinute;
        doc["colorMoon"] = config.colorMoon;
        doc["brightnessDay"] = config.brightnessDay;
        doc["brightnessNight"] = config.brightnessNight;
        doc["moonPhase"] = config.moonPhase;
        doc["useManualMoonPhase"] = config.useManualMoonPhase;
        doc["clockEnabled"] = config.clockEnabled;
        doc["ledCount"] = config.ledCount;
        doc["colorOrder"] = config.colorOrder;
        doc["ringOffset"] = config.ringOffset;
        doc["displayTime"] = config.displayTime;
        // CHANGED: send the arc angle so the form can show it
        doc["moonArcAngleOffset"] = config.moonArcAngleOffset;
        // CHANGED: day/night and location settings, plus the times in use today
        doc["useManualDayNight"] = config.useManualDayNight;
        doc["dayStartMinutes"] = config.dayStartMinutes;
        doc["nightStartMinutes"] = config.nightStartMinutes;
        doc["latitude"] = config.latitude;
        doc["longitude"] = config.longitude;
        int dayStart, nightStart;
        getDayNightTimes(config, dayStart, nightStart);
        doc["todayDayStart"] = dayStart;
        doc["todayNightStart"] = nightStart;
        // CHANGED: live moon angle setting and its current value
        doc["useManualArcAngle"] = config.useManualArcAngle;
        doc["liveArcAngle"] = (int)round(getLiveMoonAngle(config.latitude, config.longitude, time(nullptr)));
        String out;
        serializeJson(doc, out);
        request->send(200, "application/json", out);
    });

    server.begin();
}
