#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "Weather.h"
#include "Precip.h"

const unsigned long REFRESH_MS = 15UL * 60UL * 1000UL;  // CHANGED: every 15 minutes, so clock changes are picked up promptly
const unsigned long EXPIRE_MS = 60UL * 60UL * 1000UL;   // with no Wi-Fi, stop using a forecast this old
const unsigned long RETRY_MS = 60UL * 1000UL;           // after a failure

static volatile int chance = -1;
static volatile int snow = -1;
static volatile int tzMinutes = 0;      // CHANGED
static volatile bool tzValid = false;

int rainChance() { return chance; }
int snowChance() { return snow; }

bool weatherTimezone(int &minutes) {
    minutes = tzMinutes;
    return tzValid;
}

static bool fetchForecast(float latitude, float longitude) {
    String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(latitude, 2) +
                 "&longitude=" + String(longitude, 2) +
                 "&hourly=precipitation_probability,snowfall,weather_code&forecast_hours=3&timezone=auto";
    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin(url)) return false;
    bool ok = false;
    if (http.GET() == 200) {
        DynamicJsonDocument doc(2048);
        if (!deserializeJson(doc, http.getString())) {
            int highest = -1;
            for (JsonVariant v : doc["hourly"]["precipitation_probability"].as<JsonArray>()) {
                highest = max(highest, v.as<int>());
            }
            // CHANGED: the local time zone for this location, as an offset from UTC
            if (!doc["utc_offset_seconds"].isNull()) {
                tzMinutes = doc["utc_offset_seconds"].as<long>() / 60;
                tzValid = true;
                ok = true;
            }
            if (highest >= 0) {
                chance = highest;
                ok = true;
                // snow: the chance in the hours that are forecast to have snow
                int probability[6] = {0}, code[6] = {0};
                float snowfall[6] = {0};
                int hours = 0;
                JsonArray p = doc["hourly"]["precipitation_probability"].as<JsonArray>();
                JsonArray s = doc["hourly"]["snowfall"].as<JsonArray>();
                JsonArray w = doc["hourly"]["weather_code"].as<JsonArray>();
                for (; hours < 6 && hours < (int)p.size(); hours++) {
                    probability[hours] = p[hours] | 0;
                    snowfall[hours] = s[hours] | 0.0f;
                    code[hours] = w[hours] | 0;
                }
                snow = highestSnowChance(probability, snowfall, code, hours);
            }
        }
    }
    http.end();
    return ok;
}

// Runs in the background so a slow reply never freezes the LEDs
static void weatherTask(void *param) {
    const ConfigSettings &config = *static_cast<const ConfigSettings *>(param);
    unsigned long last = 0, wait = 0;
    float lat = 999, lon = 999;
    for (;;) {
        bool moved = config.latitude != lat || config.longitude != lon;
        if (WiFi.status() == WL_CONNECTED && (moved || millis() - last >= wait)) {
            if (moved) { chance = -1; snow = -1; tzValid = false; }  // CHANGED: a new place needs a new lookup
            lat = config.latitude;
            lon = config.longitude;
            last = millis();
            if (fetchForecast(lat, lon)) {
                wait = REFRESH_MS;
            } else {
                wait = RETRY_MS;
                chance = -1;
                snow = -1;
            }
        }
        if (WiFi.status() != WL_CONNECTED && millis() - last >= EXPIRE_MS) { chance = -1; snow = -1; }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void startWeather(const ConfigSettings &config) {
    static bool started = false;
    if (started) return;
    started = true;
    xTaskCreate(weatherTask, "weather", 8192, (void *)&config, 1, nullptr);
}
