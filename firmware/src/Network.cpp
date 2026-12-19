#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
// CHANGED: needed to receive JSON sent by the web page
#include <AsyncJson.h>
#include <Preferences.h>
#include "Network.h"
#include "Weather.h"  // CHANGED
#include "Effects.h"  // CHANGED
#include "Engine.h"  // CHANGED: for today's day and night times
#include <math.h>
#include <time.h>
#include <stddef.h>  // CHANGED: for offsetof
#include "WebInterface.h"

AsyncWebServer server(80);
Preferences preferences;
bool shouldRestart = false;
volatile bool factoryReset = false;  // CHANGED: set by the web page
extern volatile int powerRequest;  // CHANGED: from main.cpp
extern volatile bool clockPower;
// CHANGED: tells loop() to redraw the LEDs after a save
volatile bool shouldRedraw = false;

void initWiFi(ConfigSettings &config) {
    if (strlen(config.wifiSsid) > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(config.wifiSsid, config.wifiPassword);
        // CHANGED: allow 20 seconds, as routers can be slow
        for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);
        if (WiFi.status() == WL_CONNECTED) return;
        WiFi.disconnect();
    }
    // CHANGED: also start the setup network if the saved one can't be joined
    WiFi.mode(WIFI_AP);
    WiFi.softAP("MoonClock_Setup");
}

void loadConfig(ConfigSettings &config) {
    preferences.begin("moonclock", false);
    size_t len = preferences.getBytes("config", &config, sizeof(config));
    preferences.end();
    if (len == sizeof(config)) return;

    // CHANGED: each version added settings at the end. Keep what was saved and
    // fill in only what is missing
    const size_t v1 = offsetof(ConfigSettings, useManualDayNight);
    const size_t v2 = offsetof(ConfigSettings, useManualArcAngle);
    const size_t v3 = offsetof(ConfigSettings, effectFlags);
    const size_t v4 = offsetof(ConfigSettings, chimeFromHour);
    const size_t v5 = offsetof(ConfigSettings, specialDates);
    const size_t v6 = offsetof(ConfigSettings, rainThreshold);
    const size_t v7 = offsetof(ConfigSettings, operatingEnabled);
    const size_t v8 = offsetof(ConfigSettings, tzOffsetMinutes);
    if (len != v1 && len != v2 && len != v3 && len != v4 && len != v5 && len != v6 && len != v7 && len != v8) {
        len = 0;  // nothing usable saved, so set everything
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
    }
    if (len <= v1) {
        config.useManualDayNight = false;
        config.dayStartMinutes = 6 * 60;
        config.nightStartMinutes = 18 * 60;
    }
    if (len <= v2) config.useManualArcAngle = false;
    if (len <= v3) config.effectFlags = EFFECT_STARS;
    if (len <= v4) {
        config.chimeFromHour = 8;
        config.chimeToHour = 22;
    }
    if (len <= v5) memset(config.specialDates, 0, sizeof(config.specialDates));
    // CHANGED: defaults, only for settings that were not saved before
    if (len <= v6) {
        config.rainThreshold = 50;
        config.rainEveryMinutes = 10;
        config.rainSeconds = 8;
    }
    if (len <= v7) {
        config.operatingEnabled = 0;
        config.onMinutes = 7 * 60;
        config.offMinutes = 23 * 60;
    }
    // CHANGED: starts at UTC and is corrected within seconds of connecting
    config.tzOffsetMinutes = 0;
    saveConfig(config);
}

// CHANGED: factory reset. The next start-up sets all the defaults and, with no
// Wi-Fi saved, starts the MoonClock_Setup network
void eraseConfig() {
    preferences.begin("moonclock", false);
    preferences.clear();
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
            // CHANGED: stars on or off
            if (doc.containsKey("starsEnabled")) {
                if (doc["starsEnabled"].as<bool>()) config.effectFlags |= EFFECT_STARS;
                else config.effectFlags &= ~EFFECT_STARS;
            }
            // CHANGED: shooting stars on or off
            if (doc.containsKey("shootingEnabled")) {
                if (doc["shootingEnabled"].as<bool>()) config.effectFlags |= EFFECT_SHOOTING;
                else config.effectFlags &= ~EFFECT_SHOOTING;
            }
            // CHANGED: hourly chime settings
            if (doc.containsKey("chimeEnabled")) {
                if (doc["chimeEnabled"].as<bool>()) config.effectFlags |= EFFECT_CHIME;
                else config.effectFlags &= ~EFFECT_CHIME;
            }
            if (doc["chimeFromHour"].is<int>()) config.chimeFromHour = constrain(doc["chimeFromHour"].as<int>(), 0, 23);
            if (doc["chimeToHour"].is<int>()) config.chimeToHour = constrain(doc["chimeToHour"].as<int>(), 0, 23);
            // CHANGED: sunrise and sunset glow on or off
            if (doc.containsKey("glowEnabled")) {
                if (doc["glowEnabled"].as<bool>()) config.effectFlags |= EFFECT_GLOW;
                else config.effectFlags &= ~EFFECT_GLOW;
            }
            // CHANGED: full moon shimmer on or off
            if (doc.containsKey("fullMoonEnabled")) {
                if (doc["fullMoonEnabled"].as<bool>()) config.effectFlags |= EFFECT_FULLMOON;
                else config.effectFlags &= ~EFFECT_FULLMOON;
            }
            // CHANGED: special dates
            if (doc.containsKey("datesEnabled")) {
                if (doc["datesEnabled"].as<bool>()) config.effectFlags |= EFFECT_DATES;
                else config.effectFlags &= ~EFFECT_DATES;
            }
            if (doc.containsKey("dates")) {
                JsonArray dates = doc["dates"].as<JsonArray>();
                for (int i = 0; i < MAX_DATES; i++) {
                    config.specialDates[i].month = dates[i]["m"] | 0;
                    config.specialDates[i].day = dates[i]["d"] | 0;
                    strlcpy(config.specialDates[i].colour, dates[i]["c"] | "#FF00FF", sizeof(config.specialDates[i].colour));
                }
            }
            // CHANGED: rain ripple on or off
            if (doc.containsKey("rainEnabled")) {
                if (doc["rainEnabled"].as<bool>()) config.effectFlags |= EFFECT_RAIN;
                else config.effectFlags &= ~EFFECT_RAIN;
            }
            // CHANGED: rain ripple settings, kept within sensible limits
            if (doc["rainThreshold"].is<int>()) config.rainThreshold = constrain(doc["rainThreshold"].as<int>(), 0, 100);
            if (doc["rainEveryMinutes"].is<int>()) config.rainEveryMinutes = constrain(doc["rainEveryMinutes"].as<int>(), 1, 60);
            if (doc["rainSeconds"].is<int>()) config.rainSeconds = constrain(doc["rainSeconds"].as<int>(), 3, 30);
            // CHANGED: operating hours
            if (doc.containsKey("operatingEnabled")) config.operatingEnabled = doc["operatingEnabled"].as<bool>() ? 1 : 0;
            if (doc["onMinutes"].is<int>()) config.onMinutes = constrain(doc["onMinutes"].as<int>(), 0, 1439);
            if (doc["offMinutes"].is<int>()) config.offMinutes = constrain(doc["offMinutes"].as<int>(), 0, 1439);
            if (doc.containsKey("useManualArcAngle")) config.useManualArcAngle = doc["useManualArcAngle"];
            if (doc.containsKey("useManualDayNight")) config.useManualDayNight = doc["useManualDayNight"];
            if (doc["dayStartMinutes"].is<int>()) config.dayStartMinutes = constrain(doc["dayStartMinutes"].as<int>(), 0, 1439);
            if (doc["nightStartMinutes"].is<int>()) config.nightStartMinutes = constrain(doc["nightStartMinutes"].as<int>(), 0, 1439);
            if (doc["latitude"].is<float>()) config.latitude = constrain(doc["latitude"].as<float>(), -90.0f, 90.0f);
            if (doc["longitude"].is<float>()) config.longitude = constrain(doc["longitude"].as<float>(), -180.0f, 180.0f);
            saveConfig(config);
            // CHANGED: restart to join a newly entered network
            if (doc.containsKey("wifiSsid")) shouldRestart = true;
            shouldRedraw = true;  // CHANGED: update the LEDs straight away
            request->send(200, "application/json", "{\"status\":\"ok\"}");
        }, 4096);  // CHANGED: the default 1 KB is too small for all the settings
    server.addHandler(updateHandler);

    server.on("/config", HTTP_GET, [&config](AsyncWebServerRequest * request) {
        StaticJsonDocument<3072> doc;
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
        doc["starsEnabled"] = (config.effectFlags & EFFECT_STARS) != 0;  // CHANGED
        doc["shootingEnabled"] = (config.effectFlags & EFFECT_SHOOTING) != 0;  // CHANGED
        // CHANGED: hourly chime settings
        doc["chimeEnabled"] = (config.effectFlags & EFFECT_CHIME) != 0;
        doc["chimeFromHour"] = config.chimeFromHour;
        doc["chimeToHour"] = config.chimeToHour;
        doc["glowEnabled"] = (config.effectFlags & EFFECT_GLOW) != 0;  // CHANGED
        doc["fullMoonEnabled"] = (config.effectFlags & EFFECT_FULLMOON) != 0;  // CHANGED
        // CHANGED: special dates
        doc["datesEnabled"] = (config.effectFlags & EFFECT_DATES) != 0;
        JsonArray dates = doc.createNestedArray("dates");
        for (int i = 0; i < MAX_DATES; i++) {
            JsonObject d = dates.createNestedObject();
            d["m"] = config.specialDates[i].month;
            d["d"] = config.specialDates[i].day;
            d["c"] = config.specialDates[i].colour;
        }
        // CHANGED: rain ripple setting and latest forecast
        doc["rainEnabled"] = (config.effectFlags & EFFECT_RAIN) != 0;
        doc["rainChance"] = rainChance();
        doc["rainThreshold"] = config.rainThreshold;  // CHANGED
        doc["rainEveryMinutes"] = config.rainEveryMinutes;
        doc["rainSeconds"] = config.rainSeconds;
        // CHANGED: operating hours and whether the clock is on now
        doc["operatingEnabled"] = config.operatingEnabled != 0;
        doc["onMinutes"] = config.onMinutes;
        doc["offMinutes"] = config.offMinutes;
        doc["clockOn"] = clockPower;
        // CHANGED: local time at the chosen location, for the page to show
        struct tm now = {};
        char local[8] = "--:--";
        if (getLocalTime(&now, 10)) snprintf(local, sizeof(local), "%02d:%02d", now.tm_hour, now.tm_min);
        doc["localTime"] = local;
        doc["utcOffsetMinutes"] = config.tzOffsetMinutes;
        String out;
        serializeJson(doc, out);
        request->send(200, "application/json", out);
    });

    // CHANGED: test button for effects
    server.on("/demo", HTTP_POST, [](AsyncWebServerRequest * request) {
        String name = request->hasParam("effect") ? request->getParam("effect")->value() : String("stars");
        requestDemo(name == "rain" ? EFFECT_RAIN : name == "dates" ? EFFECT_DATES : name == "xmas" ? EFFECT_XMAS : name == "newyear" ? EFFECT_NEWYEAR : name == "timer" ? EFFECT_TIMER : name == "fullmoon" ? EFFECT_FULLMOON : name == "glow" ? EFFECT_GLOW : name == "chime" ? EFFECT_CHIME : name == "shooting" ? EFFECT_SHOOTING : EFFECT_STARS);
        request->send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // CHANGED: countdown timer: POST starts or cancels, GET reports time left
    server.on("/timer", HTTP_POST, [](AsyncWebServerRequest * request) {
        long minutes = request->hasParam("minutes") ? request->getParam("minutes")->value().toInt() : 0;
        setTimer(constrain(minutes, 0L, 180L) * 60);
        request->send(200, "application/json", "{\"status\":\"ok\"}");
    });
    server.on("/timer", HTTP_GET, [](AsyncWebServerRequest * request) {
        request->send(200, "application/json", "{\"remaining\":" + String(timerRemaining()) + "}");
    });

    // CHANGED: factory reset, done by loop() after this reply has been sent
    server.on("/reset", HTTP_POST, [](AsyncWebServerRequest * request) {
        factoryReset = true;
        request->send(200, "application/json", "{\"status\":\"resetting\"}");
    });

    // A hidden address (not on the web page) that previews the surprise
    server.on("/birthday", HTTP_GET, [](AsyncWebServerRequest * request) {
        requestDemo(EFFECT_BIRTHDAY);
        request->send(200, "text/plain", "Surprise playing!");
    });

    // CHANGED: manual on/off button
    server.on("/power", HTTP_POST, [](AsyncWebServerRequest * request) {
        String state = request->hasParam("state") ? request->getParam("state")->value() : String("toggle");
        powerRequest = state == "on" ? 1 : state == "off" ? 0 : (clockPower ? 0 : 1);
        request->send(200, "application/json", "{\"status\":\"ok\"}");
    });
    server.on("/power", HTTP_GET, [](AsyncWebServerRequest * request) {
        request->send(200, "application/json", clockPower ? "{\"on\":true}" : "{\"on\":false}");
    });

    server.begin();
}
