#include "Pagan.h"
#include <ArduinoJson.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------------------
// Dates as day numbers, so a UTC time can be turned into a local date
// ---------------------------------------------------------------------------
static long daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void civilFromDays(long z, int &y, int &m, int &d) {
    z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long yy = yoe + era * 400;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1);
    m = (int)(mp < 10 ? mp + 3 : mp - 9);
    y = (int)(yy + (m <= 2));
}

// Minutes since 1 Jan 1970 (UTC)
static long long utcMinutes(int y, int m, int d, int hh, int mm) {
    return (long long)daysFromCivil(y, m, d) * 1440 + hh * 60 + mm;
}

// The local calendar date of a UTC moment
static void localDate(long long minutes, int tzMinutes, int &y, int &m, int &d) {
    long long local = minutes + tzMinutes;
    long long days = local >= 0 ? local / 1440 : -((-local + 1439) / 1440);
    civilFromDays((long)days, y, m, d);
}

const char *paganName(int kind) {
    static const char *const names[PAGAN_KIND_COUNT] = {
        "Samhain", "Yule", "Imbolc", "Ostara", "Beltane", "Litha", "Lughnasadh", "Mabon",
        "Blood moon", "Blue moon", "Supermoon"
    };
    return (kind >= 0 && kind < PAGAN_KIND_COUNT) ? names[kind] : "";
}

static bool isSeason(int kind) {
    return kind == PAGAN_YULE || kind == PAGAN_OSTARA || kind == PAGAN_LITHA || kind == PAGAN_MABON;
}

// ---------------------------------------------------------------------------
// Solstices and equinoxes: fetched, built in, or worked out
// ---------------------------------------------------------------------------
static const int MAX_FETCHED = 8;
struct Fetched { int year; int kind; int month, day, hour, minute; };
static Fetched fetched[MAX_FETCHED];
static int fetchedCount = 0;

void paganClearFetched() { fetchedCount = 0; }

bool paganHaveFetched(int year) {
    for (int i = 0; i < fetchedCount; i++) if (fetched[i].year == year) return true;
    return false;
}

// Meeus, "Astronomical Algorithms", chapter 27: the mean moment of each, in Julian days
bool paganSeasonEstimate(int year, int kind, int &month, int &day, int &hour, int &minute) {
    double Y = (year - 2000) / 1000.0, jde;
    switch (kind) {
        case PAGAN_OSTARA: jde = 2451623.80984 + 365242.37404 * Y + 0.05169 * Y * Y - 0.00411 * Y * Y * Y - 0.00057 * Y * Y * Y * Y; break;
        case PAGAN_LITHA:  jde = 2451716.56767 + 365241.62603 * Y + 0.00325 * Y * Y + 0.00888 * Y * Y * Y - 0.00030 * Y * Y * Y * Y; break;
        case PAGAN_MABON:  jde = 2451810.21715 + 365242.01767 * Y - 0.11575 * Y * Y + 0.00337 * Y * Y * Y + 0.00078 * Y * Y * Y * Y; break;
        case PAGAN_YULE:   jde = 2451900.05952 + 365242.74049 * Y - 0.06223 * Y * Y - 0.00823 * Y * Y * Y + 0.00032 * Y * Y * Y * Y; break;
        default: return false;
    }
    // Julian day (noon based) to days since 1970 and minutes into the day, UTC
    double days = jde - 2440587.5;
    long whole = (long)floor(days);
    int y, m, d;
    civilFromDays(whole, y, m, d);
    int minutes = (int)floor((days - whole) * 1440.0 + 0.5);
    if (minutes >= 1440) { minutes -= 1440; civilFromDays(whole + 1, y, m, d); }
    month = m; day = d; hour = minutes / 60; minute = minutes % 60;
    return true;
}

static bool seasonFromTable(int year, int kind, int &month, int &day, int &hour, int &minute) {
    for (int i = 0; i < kPaganTableCount; i++) {
        const PaganEvent &e = kPaganTable[i];
        if (e.year == year && e.kind == kind) {
            month = e.month; day = e.day; hour = e.hour; minute = e.minute;
            return true;
        }
    }
    return false;
}

bool paganSeason(int year, int kind, int &month, int &day, int &hour, int &minute) {
    if (!isSeason(kind)) return false;
    for (int i = 0; i < fetchedCount; i++) {
        if (fetched[i].year == year && fetched[i].kind == kind) {
            month = fetched[i].month; day = fetched[i].day; hour = fetched[i].hour; minute = fetched[i].minute;
            return true;
        }
    }
    if (seasonFromTable(year, kind, month, day, hour, minute)) return true;
    return paganSeasonEstimate(year, kind, month, day, hour, minute);
}

// What the reply from the US Naval Observatory looks like:
//   {"data":[{"phenom":"Equinox","month":3,"day":20,"year":2026,"time":"14:46"}, ...]}
// with the time in UTC. Only entries that agree with our own date to within a day are kept.
int paganParseSeasonsJson(const char *json, int year) {
    DynamicJsonDocument doc(4096);
    if (!json || deserializeJson(doc, json)) return 0;
    JsonArray data = doc["data"].as<JsonArray>();
    if (data.isNull()) return 0;
    int kept = 0;
    for (JsonObject item : data) {
        const char *phenom = item["phenom"] | "";
        int month = item["month"] | 0, day = item["day"] | 0, y = item["year"] | year;
        const char *time = item["time"] | "";
        int hour = -1, minute = -1;
        if (sscanf(time, "%d:%d", &hour, &minute) != 2) continue;
        if (y != year || month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 23 || minute < 0 || minute > 59) continue;

        int kind = -1;
        if (!strcmp(phenom, "Equinox")) kind = month == 3 ? PAGAN_OSTARA : month == 9 ? PAGAN_MABON : -1;
        else if (!strcmp(phenom, "Solstice")) kind = month == 6 ? PAGAN_LITHA : month == 12 ? PAGAN_YULE : -1;
        if (kind < 0) continue;

        // does it agree with what we already know?
        int em, ed, eh, emin;
        bool known = seasonFromTable(year, kind, em, ed, eh, emin) || paganSeasonEstimate(year, kind, em, ed, eh, emin);
        if (!known) continue;
        long long ours = utcMinutes(year, em, ed, eh, emin), theirs = utcMinutes(year, month, day, hour, minute);
        if (llabs(ours - theirs) > 24 * 60) continue;

        // keep it, replacing an earlier one for the same year and kind
        int slot = -1;
        for (int i = 0; i < fetchedCount; i++) if (fetched[i].year == year && fetched[i].kind == kind) slot = i;
        if (slot < 0) {
            if (fetchedCount >= MAX_FETCHED) {  // make room: drop the oldest
                memmove(&fetched[0], &fetched[4], sizeof(Fetched) * (MAX_FETCHED - 4));
                fetchedCount -= 4;
            }
            slot = fetchedCount++;
        }
        fetched[slot] = { year, kind, month, day, hour, minute };
        kept++;
    }
    return kept;
}

// ---------------------------------------------------------------------------
// Which day is it?
// ---------------------------------------------------------------------------
static bool fixedDate(int kind, int &month, int &day) {
    switch (kind) {
        case PAGAN_SAMHAIN:    month = 10; day = 31; return true;
        case PAGAN_IMBOLC:     month = 2;  day = 1;  return true;
        case PAGAN_BELTANE:    month = 5;  day = 1;  return true;
        case PAGAN_LUGHNASADH: month = 8;  day = 1;  return true;
        default: return false;
    }
}

// A moon event belongs to a whole night, named after the date of its evening. Taking 12
// hours off its local time gives that date: before noon it is the night just ending, and
// from noon on it is the night to come.
static const int NOON = 12 * 60;

// Does an event of this kind fall on this local date? (For moon events: on this date's night.)
static bool onLocalDate(int kind, int year, int month, int day, int tz) {
    int fm, fd;
    if (fixedDate(kind, fm, fd)) return month == fm && day == fd;

    // an event in this year, the one before or the one after can land here after the time zone
    for (int ey = year - 1; ey <= year + 1; ey++) {
        if (isSeason(kind)) {
            int m, d, h, mi;
            if (!paganSeason(ey, kind, m, d, h, mi)) continue;
            int ly, lm, ld;
            localDate(utcMinutes(ey, m, d, h, mi), tz, ly, lm, ld);
            if (ly == year && lm == month && ld == day) return true;
        } else {
            for (int i = 0; i < kPaganTableCount; i++) {
                const PaganEvent &e = kPaganTable[i];
                if (e.kind != kind || e.year != ey) continue;
                int ly, lm, ld;
                localDate(utcMinutes(e.year, e.month, e.day, e.hour, e.minute) - NOON, tz, ly, lm, ld);
                if (ly == year && lm == month && ld == day) return true;
            }
        }
    }
    return false;
}

int paganToday(int year, int month, int day, int tz) {
    static const int order[] = { PAGAN_BLOOD, PAGAN_BLUE, PAGAN_SAMHAIN, PAGAN_YULE, PAGAN_IMBOLC, PAGAN_OSTARA,
                                 PAGAN_BELTANE, PAGAN_LITHA, PAGAN_LUGHNASADH, PAGAN_MABON, PAGAN_SUPER };
    for (int kind : order) if (onLocalDate(kind, year, month, day, tz)) return kind;
    return -1;
}

int paganMoonNight(int year, int month, int day, int minuteOfDay, int tz) {
    int y, m, d;
    localDate(utcMinutes(year, month, day, 0, minuteOfDay) - NOON, 0, y, m, d);  // the date this night began
    static const int order[] = { PAGAN_BLOOD, PAGAN_BLUE, PAGAN_SUPER };
    for (int kind : order) if (onLocalDate(kind, y, m, d, tz)) return kind;
    return -1;
}

int paganNow(int year, int month, int day, int minuteOfDay, int tz, bool night, bool festivalHours) {
    int moon = night ? paganMoonNight(year, month, day, minuteOfDay, tz) : -1;
    if (moon == PAGAN_BLOOD || moon == PAGAN_BLUE) return moon;
    if (festivalHours) {
        for (int kind = PAGAN_SAMHAIN; kind <= PAGAN_MABON; kind++) {
            if (onLocalDate(kind, year, month, day, tz)) return kind;
        }
    }
    return moon;
}

bool paganNext(int year, int month, int day, int tz, int &kind, int &oy, int &om, int &od, int &daysAway) {
    long start = daysFromCivil(year, month, day);
    for (int n = 0; n < 400; n++) {
        int y, m, d;
        civilFromDays(start + n, y, m, d);
        int k = paganToday(y, m, d, tz);
        if (k >= 0) {
            kind = k; oy = y; om = m; od = d; daysAway = n;
            return true;
        }
    }
    return false;
}
