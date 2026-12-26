#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
// CHANGED: needed to receive JSON sent by the web page
#include <AsyncJson.h>
#include "PrefsStore.h"
#include "Settings.h"
#include "Network.h"
#include "Weather.h"  // CHANGED
#include "Pagan.h"
#include "FirmwareUpdate.h"
#include "Version.h"
#include "Effects.h"  // CHANGED
#include "Engine.h"  // CHANGED: for today's day and night times
#include <math.h>
#include <time.h>
#include "WebInterface.h"

AsyncWebServer server(80);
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

// Settings are saved one by one in flash memory (see Settings.cpp). Settings saved
// by older versions as a single block are moved across the first time.
void loadConfig(ConfigSettings &config) {
    PrefsStore store;
    loadSettings(store, config);
}

void saveConfig(ConfigSettings &config) {
    PrefsStore store;
    saveSettings(store, config);
}

// Factory reset: erases everything. The next start-up uses the defaults and, with
// no Wi-Fi saved, starts the MoonClock_Setup network
void eraseConfig() {
    PrefsStore store;
    store.clear();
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
            applySettingsJson(doc, config);  // checks types and keeps numbers within limits
            saveConfig(config);
            // CHANGED: restart to join a newly entered network
            if (doc.containsKey("wifiSsid")) shouldRestart = true;
            shouldRedraw = true;  // CHANGED: update the LEDs straight away
            request->send(200, "application/json", "{\"status\":\"ok\"}");
        }, 4096);  // CHANGED: the default 1 KB is too small for all the settings
    server.addHandler(updateHandler);

    server.on("/config", HTTP_GET, [&config](AsyncWebServerRequest * request) {
        StaticJsonDocument<4096> doc;
        char paganText[64] = "";  // must outlive the JSON below
        JsonObject root = doc.to<JsonObject>();
        settingsToJson(config, root);  // every saved setting the page shows

        // values worked out from the time, not saved
        int dayStart, nightStart;
        getDayNightTimes(config, dayStart, nightStart);
        root["todayDayStart"] = dayStart;
        root["todayNightStart"] = nightStart;
        root["liveArcAngle"] = (int)round(getLiveMoonAngle(config.latitude, config.longitude, time(nullptr)));
        root["rainChance"] = rainChance();
        root["snowChance"] = snowChance();
        root["clockOn"] = clockPower;
        root["firmwareVersion"] = MOONCLOCK_BUILD_NAME;
        root["updatePasswordSet"] = updatePasswordSet();
        struct tm now = {};
        char local[8] = "--:--";
        if (getLocalTime(&now, 10)) snprintf(local, sizeof(local), "%02d:%02d", now.tm_hour, now.tm_min);
        root["localTime"] = local;

        // the pagan days: the next one, and where the dates came from
        struct tm lt = {};
        root["paganSource"] = "built-in";
        if (getLocalTime(&lt, 10)) {
            static const char *const months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
            int kind, y, m, d, days;
            int minutes = lt.tm_hour * 60 + lt.tm_min;
            int moon = paganMoonNight(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, minutes, config.tzOffsetMinutes);
            if (moon >= 0 && minutes < 12 * 60 && minutes < dayStart) {  // last night's event, until dawn
                snprintf(paganText, sizeof(paganText), "%s (now, until dawn)", paganName(moon));
            } else if (paganNext(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, config.tzOffsetMinutes, kind, y, m, d, days)) {
                char when[24];
                bool atNight = kind >= PAGAN_BLOOD;
                if (days == 0) strcpy(when, atNight ? "tonight" : "today");
                else if (days == 1) strcpy(when, "tomorrow");
                else snprintf(when, sizeof(when), "in %d days", days);
                snprintf(paganText, sizeof(paganText), "%s, %s%d %s (%s)", paganName(kind), atNight ? "night of " : "", d, months[m - 1], when);
            }
            if (paganHaveFetched(lt.tm_year + 1900)) root["paganSource"] = "internet";
        }
        root["paganNext"] = paganText;
        String out;
        serializeJson(doc, out);
        request->send(200, "application/json", out);
    });

    // CHANGED: test button for effects
    server.on("/demo", HTTP_POST, [](AsyncWebServerRequest * request) {
        String name = request->hasParam("effect") ? request->getParam("effect")->value() : String("stars");
        if (name.startsWith("pagan")) {  // "pagan0" to "pagan10": one for each PaganKind
            int kind = constrain(name.substring(5).toInt(), 0, PAGAN_KIND_COUNT - 1);
            requestDemo(EFFECT_PAGAN_TEST + kind);
            request->send(200, "application/json", "{\"status\":\"ok\"}");
            return;
        }
        requestDemo(name == "rain" ? EFFECT_RAIN : name == "snow" ? EFFECT_SNOW : name == "dates" ? EFFECT_DATES : name == "xmas" ? EFFECT_XMAS : name == "newyear" ? EFFECT_NEWYEAR : name == "timer" ? EFFECT_TIMER : name == "fullmoon" ? EFFECT_FULLMOON : name == "glow" ? EFFECT_GLOW : name == "chime" ? EFFECT_CHIME : name == "shooting" ? EFFECT_SHOOTING : EFFECT_STARS);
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

    // Factory reset, done by loop() after this reply has been sent. It needs the update password
    server.on("/reset", HTTP_POST, [](AsyncWebServerRequest * request) {
        if (!requireUpdatePassword(request)) return;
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

    initFirmwareUpdate(server);  // wireless program update

    server.begin();
}
