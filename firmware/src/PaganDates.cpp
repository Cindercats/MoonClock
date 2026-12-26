#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include "Pagan.h"
#include "PaganDates.h"

// Collects the dates of the solstices and equinoxes from the US Naval Observatory:
//   https://aa.usno.navy.mil/api/seasons?year=2026   (times in UTC)
// It asks once a week, and again soon if it could not get an answer. Whatever comes
// back is checked by paganParseSeasonsJson: a reply that disagrees with the clock's own
// dates by more than a day is thrown away. If the internet is unavailable the built-in
// dates are used, so the pagan days never depend on this working.

static const unsigned long WEEK_MS = 7UL * 24 * 3600 * 1000;
static const unsigned long RETRY_MS = 30UL * 60 * 1000;

static bool fetchYear(int year) {
    WiFiClientSecure client;
    client.setInsecure();  // the reply is checked against our own dates, so it cannot mislead the clock
    HTTPClient http;
    http.setTimeout(8000);
    String url = "https://aa.usno.navy.mil/api/seasons?year=" + String(year) + "&tz=0&dst=false";
    if (!http.begin(client, url)) return false;
    bool ok = false;
    int code = http.GET();
    if (code == 200) {
        String body = http.getString();
        int kept = paganParseSeasonsJson(body.c_str(), year);
        Serial.printf("pagan dates %d: kept %d of 4 from the internet\n", year, kept);
        ok = kept > 0;
    } else {
        Serial.printf("pagan dates %d: HTTP %d\n", year, code);
    }
    http.end();
    return ok;
}

static void paganTask(void *) {
    unsigned long nextTry = 0;
    for (;;) {
        struct tm t = {};
        if (WiFi.status() == WL_CONNECTED && getLocalTime(&t, 10) && t.tm_year + 1900 >= 2026 &&
            (long)(millis() - nextTry) >= 0) {
            int year = t.tm_year + 1900;
            bool ok = fetchYear(year);
            if (t.tm_mon >= 10) ok = fetchYear(year + 1) && ok;  // in November and December, also next year
            nextTry = millis() + (ok ? WEEK_MS : RETRY_MS);
        }
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void startPaganDates() {
    static bool started = false;
    if (started) return;
    started = true;
    xTaskCreate(paganTask, "pagan", 12288, nullptr, 1, nullptr);  // the secure connection needs a big stack
}
