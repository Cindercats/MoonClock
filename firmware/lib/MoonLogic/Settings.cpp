#include "Settings.h"
#include "LegacyConfig.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define OFF(field) offsetof(ConfigSettings, field)
#define SZ(field) sizeof(((ConfigSettings *)nullptr)->field)

// ---------------------------------------------------------------------------
// THE TABLE: one line per setting.
//   name, key, kind, offset, size, minimum, maximum, default, default text, flag bit, fromWeb, toWeb
// ---------------------------------------------------------------------------
static const SettingDesc kSettings[] = {
    // Wi-Fi
    {"wifiSsid",           "wifiSsid",    KIND_TEXT,  OFF(wifiSsid),           SZ(wifiSsid),           0, 0, 0, "", 0, true, true},
    {"wifiPassword",       "wifiPass",    KIND_TEXT,  OFF(wifiPassword),       SZ(wifiPassword),       0, 0, 0, "", 0, true, false},

    // Time (for testing)
    {"testHour",           "testHour",    KIND_INT,   OFF(testHour),           SZ(testHour),           0, 23, 12, nullptr, 0, true, true},
    {"testMinute",         "testMinute",  KIND_INT,   OFF(testMinute),         SZ(testMinute),         0, 59, 0, nullptr, 0, true, true},
    {"useManualTime",      "manTime",     KIND_BOOL,  OFF(useManualTime),      SZ(useManualTime),      0, 1, 0, nullptr, 0, true, true},

    // Colours
    {"colorHour",          "colHour",     KIND_TEXT,  OFF(colorHour),          SZ(colorHour),          0, 0, 0, "#FF0000", 0, true, true},
    {"colorMinute",        "colMinute",   KIND_TEXT,  OFF(colorMinute),        SZ(colorMinute),        0, 0, 0, "#00FF00", 0, true, true},
    {"colorSecond",        "colSecond",   KIND_TEXT,  OFF(colorSecond),        SZ(colorSecond),        0, 0, 0, "#0000FF", 0, true, true},
    {"colorMoon",          "colMoon",     KIND_TEXT,  OFF(colorMoon),          SZ(colorMoon),          0, 0, 0, "#FFFFFF", 0, true, true},

    // Brightness
    {"brightnessDay",      "brDay",       KIND_FLOAT, OFF(brightnessDay),      SZ(brightnessDay),      0, 1, 1.0, nullptr, 0, true, true},
    {"brightnessNight",    "brNight",     KIND_FLOAT, OFF(brightnessNight),    SZ(brightnessNight),    0, 1, 0.1, nullptr, 0, true, true},
    {"brightnessHandsDay", "brHandDay",   KIND_FLOAT, OFF(brightnessHandsDay), SZ(brightnessHandsDay), 0, 1, 1.0, nullptr, 0, true, true},
    {"brightnessHandsNight", "brHandNight", KIND_FLOAT, OFF(brightnessHandsNight), SZ(brightnessHandsNight), 0, 1, 0.1, nullptr, 0, true, true},
    {"useManualHands",     "manHands",    KIND_BOOL,  OFF(useManualHands),     SZ(useManualHands),     0, 1, 0, nullptr, 0, true, true},
    {"manualHands",        "manHandLvl",  KIND_FLOAT, OFF(manualHands),        SZ(manualHands),        0.05, 1, 0.5, nullptr, 0, true, true},
    {"dynamicBrightness",  "dynBright",   KIND_BOOL,  OFF(dynamicBrightness),  SZ(dynamicBrightness),  0, 1, 0, nullptr, 0, true, true},
    {"newMoonLevel",       "newMoonLvl",  KIND_FLOAT, OFF(newMoonLevel),       SZ(newMoonLevel),       0.1, 1, 0.3, nullptr, 0, true, true},

    // Moon
    {"moonPhase",          "moonPhase",   KIND_FLOAT, OFF(moonPhase),          SZ(moonPhase),          0, 1, 0.5, nullptr, 0, true, true},
    {"useManualMoonPhase", "manPhase",    KIND_BOOL,  OFF(useManualMoonPhase), SZ(useManualMoonPhase), 0, 1, 0, nullptr, 0, true, true},
    {"moonArcAngleOffset", "arcAngle",    KIND_FLOAT, OFF(moonArcAngleOffset), SZ(moonArcAngleOffset), 0, 360, 0, nullptr, 0, true, true},
    {"useManualArcAngle",  "manArc",      KIND_BOOL,  OFF(useManualArcAngle),  SZ(useManualArcAngle),  0, 1, 0, nullptr, 0, true, true},

    // Display
    {"displayTime",        "dispTime",    KIND_BOOL,  OFF(displayTime),        SZ(displayTime),        0, 1, 1, nullptr, 0, true, true},
    {"secondHand",         "secondHand",  KIND_BOOL,  OFF(secondHand),         SZ(secondHand),         0, 1, 0, nullptr, 0, true, true},
    {"hourWidth",          "hourWidth",   KIND_INT,   OFF(hourWidth),          SZ(hourWidth),          1, 5, 3, nullptr, 0, true, true},
    {"minuteWidth",        "minWidth",    KIND_INT,   OFF(minuteWidth),        SZ(minuteWidth),        1, 5, 3, nullptr, 0, true, true},
    {"secondWidth",        "secWidth",    KIND_INT,   OFF(secondWidth),        SZ(secondWidth),        1, 5, 1, nullptr, 0, true, true},
    {"dynamicWidth",       "dynWidth",    KIND_BOOL,  OFF(dynamicWidth),       SZ(dynamicWidth),       0, 1, 0, nullptr, 0, true, true},
    {"ledCount",           "ledCount",    KIND_INT,   OFF(ledCount),           SZ(ledCount),           MIN_LED_COUNT, NUM_LEDS, DEFAULT_LED_COUNT, nullptr, 0, true, true},

    // Location
    {"latitude",           "lat",         KIND_FLOAT, OFF(latitude),           SZ(latitude),           -90, 90, 51.5, nullptr, 0, true, true},
    {"longitude",          "lon",         KIND_FLOAT, OFF(longitude),          SZ(longitude),          -180, 180, -0.1, nullptr, 0, true, true},
    {"tzOffsetMinutes",    "tzOffset",    KIND_INT,   OFF(tzOffsetMinutes),    SZ(tzOffsetMinutes),    -720, 840, 0, nullptr, 0, false, false},
    {"utcOffsetMinutes",   nullptr,       KIND_INT,   OFF(tzOffsetMinutes),    SZ(tzOffsetMinutes),    -720, 840, 0, nullptr, 0, false, true},

    // Day and night
    {"useManualDayNight",  "manDayNight", KIND_BOOL,  OFF(useManualDayNight),  SZ(useManualDayNight),  0, 1, 0, nullptr, 0, true, true},
    {"dayStartMinutes",    "dayStart",    KIND_INT,   OFF(dayStartMinutes),    SZ(dayStartMinutes),    0, 1439, 360, nullptr, 0, true, true},
    {"nightStartMinutes",  "nightStart",  KIND_INT,   OFF(nightStartMinutes),  SZ(nightStartMinutes),  0, 1439, 1080, nullptr, 0, true, true},

    // Effects. The tick boxes are bits of one saved number
    {"effectFlags",        "effects",     KIND_INT,   OFF(effectFlags),        SZ(effectFlags),        0, 65535, EFFECT_STARS, nullptr, 0, false, false},
    {"starsEnabled",       nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_STARS, true, true},
    {"shootingEnabled",    nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_SHOOTING, true, true},
    {"chimeEnabled",       nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_CHIME, true, true},
    {"glowEnabled",        nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_GLOW, true, true},
    {"fullMoonEnabled",    nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_FULLMOON, true, true},
    {"datesEnabled",       nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_DATES, true, true},
    {"rainEnabled",        nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_RAIN, true, true},
    {"snowEnabled",        nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_SNOW, true, true},
    {"paganEnabled",       nullptr,       KIND_FLAG,  OFF(effectFlags),        SZ(effectFlags),        0, 1, 0, nullptr, EFFECT_PAGAN, true, true},
    {"chimeFromHour",      "chimeFrom",   KIND_INT,   OFF(chimeFromHour),      SZ(chimeFromHour),      0, 23, 8, nullptr, 0, true, true},
    {"chimeToHour",        "chimeTo",     KIND_INT,   OFF(chimeToHour),        SZ(chimeToHour),        0, 23, 22, nullptr, 0, true, true},
    {"rainThreshold",      "rainPct",     KIND_INT,   OFF(rainThreshold),      SZ(rainThreshold),      0, 100, 50, nullptr, 0, true, true},
    {"rainEveryMinutes",   "rainEvery",   KIND_INT,   OFF(rainEveryMinutes),   SZ(rainEveryMinutes),   1, 60, 10, nullptr, 0, true, true},
    {"rainSeconds",        "rainSecs",    KIND_INT,   OFF(rainSeconds),        SZ(rainSeconds),        3, 30, 8, nullptr, 0, true, true},
    {"rainBrightness",     "rainBright",  KIND_FLOAT, OFF(rainBrightness),     SZ(rainBrightness),     0.1, 1, 0.5, nullptr, 0, true, true},
    {"snowThreshold",      "snowPct",     KIND_INT,   OFF(snowThreshold),      SZ(snowThreshold),      1, 100, 30, nullptr, 0, true, true},
    {"snowBrightness",     "snowBright",  KIND_FLOAT, OFF(snowBrightness),     SZ(snowBrightness),     0.1, 1, 0.5, nullptr, 0, true, true},

    // Operating hours
    {"operatingEnabled",   "opEnabled",   KIND_BOOL,  OFF(operatingEnabled),   SZ(operatingEnabled),   0, 1, 0, nullptr, 0, true, true},
    {"onMinutes",          "opOn",        KIND_INT,   OFF(onMinutes),          SZ(onMinutes),          0, 1439, 420, nullptr, 0, true, true},
    {"offMinutes",         "opOff",       KIND_INT,   OFF(offMinutes),         SZ(offMinutes),         0, 1439, 1380, nullptr, 0, true, true},
};
static const size_t kSettingCount = sizeof(kSettings) / sizeof(kSettings[0]);

const char *const kRuntimeConfigFields[] = {
    "dates", "todayDayStart", "todayNightStart", "liveArcAngle", "rainChance", "snowChance",
    "clockOn", "localTime", "paganNext", "paganSource", "firmwareVersion", "updatePasswordSet", nullptr
};

const SettingDesc *settingDescriptors(size_t &count) {
    count = kSettingCount;
    return kSettings;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static uint8_t *fieldOf(ConfigSettings &config, const SettingDesc &d) {
    return reinterpret_cast<uint8_t *>(&config) + d.offset;
}
static const uint8_t *fieldOf(const ConfigSettings &config, const SettingDesc &d) {
    return reinterpret_cast<const uint8_t *>(&config) + d.offset;
}

static void copyText(char *dest, size_t size, const char *source) {
    if (size == 0) return;
    strncpy(dest, source ? source : "", size - 1);
    dest[size - 1] = '\0';
}

static double clampNumber(double value, double minimum, double maximum) {
    if (value != value) return minimum;  // not a number
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}

static double readNumber(const ConfigSettings &config, const SettingDesc &d) {
    const uint8_t *p = fieldOf(config, d);
    switch (d.kind) {
        case KIND_INT: return *reinterpret_cast<const int *>(p);
        case KIND_BOOL: return *reinterpret_cast<const bool *>(p) ? 1 : 0;
        case KIND_FLOAT: return *reinterpret_cast<const float *>(p);
        case KIND_FLAG: return (*reinterpret_cast<const int *>(p) & d.mask) ? 1 : 0;
        default: return 0;
    }
}

// Stores a number in its field, within the limits
static void writeNumber(ConfigSettings &config, const SettingDesc &d, double value) {
    uint8_t *p = fieldOf(config, d);
    switch (d.kind) {
        case KIND_INT: *reinterpret_cast<int *>(p) = (int)lround(clampNumber(value, d.minimum, d.maximum)); break;
        case KIND_BOOL: *reinterpret_cast<bool *>(p) = value != 0; break;
        case KIND_FLOAT: *reinterpret_cast<float *>(p) = (float)clampNumber(value, d.minimum, d.maximum); break;
        case KIND_FLAG: {
            int *flags = reinterpret_cast<int *>(p);
            if (value != 0) *flags |= d.mask; else *flags &= ~d.mask;
            break;
        }
        default: break;
    }
}

static const char *kDefaultDateColour = "#FF00FF";

static void dateKey(int index, char *out, size_t size) { snprintf(out, size, "date%d", index); }

static void cleanDate(SpecialDate &d) {
    if (d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31) { d.month = 0; d.day = 0; }
    if (d.year < 2000 || d.year > 2099) d.year = 0;  // 0 = every year
    d.colour[sizeof(d.colour) - 1] = '\0';
    if (d.colour[0] != '#') copyText(d.colour, sizeof(d.colour), kDefaultDateColour);
}

// A hand needs a middle LED, so 2 becomes 3 and 4 becomes 5
static void cleanWidths(ConfigSettings &config) {
    config.hourWidth |= 1;
    config.minuteWidth |= 1;
    config.secondWidth |= 1;
}

// ---------------------------------------------------------------------------
// Defaults
// ---------------------------------------------------------------------------
void setDefaultSettings(ConfigSettings &config) {
    memset(&config, 0, sizeof(config));
    for (size_t i = 0; i < kSettingCount; i++) {
        const SettingDesc &d = kSettings[i];
        if (!d.key) continue;
        if (d.kind == KIND_TEXT) copyText(reinterpret_cast<char *>(fieldOf(config, d)), d.size, d.defaultText);
        else writeNumber(config, d, d.defaultNumber);
    }
    config.clockEnabled = true;
    for (SpecialDate &d : config.specialDates) copyText(d.colour, sizeof(d.colour), kDefaultDateColour);
}

// ---------------------------------------------------------------------------
// Settings saved by older versions as one block of bytes
// ---------------------------------------------------------------------------
static bool isKnownLegacySize(size_t len) {
    return len == offsetof(LegacyConfig, useManualDayNight) ||
           len == offsetof(LegacyConfig, useManualArcAngle) ||
           len == offsetof(LegacyConfig, effectFlags) ||
           len == offsetof(LegacyConfig, chimeFromHour) ||
           len == offsetof(LegacyConfig, specialDates) ||
           len == offsetof(LegacyConfig, rainThreshold) ||
           len == offsetof(LegacyConfig, operatingEnabled) ||
           len == offsetof(LegacyConfig, tzOffsetMinutes) ||
           len == sizeof(LegacyConfig);
}

// Copies each field the old version had. Fields it did not have keep their defaults.
static void migrateLegacy(const LegacyConfig &old, size_t len, ConfigSettings &config) {
    #define HAVE(field) (offsetof(LegacyConfig, field) + sizeof(old.field) <= len)
    #define COPY(field) if (HAVE(field)) config.field = old.field
    #define COPY_BOOL(field) if (HAVE(field)) config.field = old.field != 0
    #define COPY_TEXT(field) if (HAVE(field)) copyText(config.field, sizeof(config.field), old.field)
    COPY_TEXT(wifiSsid); COPY_TEXT(wifiPassword);
    COPY(testHour); COPY(testMinute); COPY_BOOL(useManualTime);
    COPY_TEXT(colorHour); COPY_TEXT(colorMinute); COPY_TEXT(colorMoon);
    COPY(brightnessDay); COPY(brightnessNight);
    COPY(moonPhase); COPY_BOOL(useManualMoonPhase); COPY(moonArcAngleOffset); COPY_BOOL(useManualArcAngle);
    COPY_BOOL(displayTime); COPY(ledCount);
    COPY(latitude); COPY(longitude); COPY(tzOffsetMinutes);
    COPY_BOOL(useManualDayNight); COPY(dayStartMinutes); COPY(nightStartMinutes);
    COPY(effectFlags); COPY(chimeFromHour); COPY(chimeToHour);
    COPY(rainThreshold); COPY(rainEveryMinutes); COPY(rainSeconds);
    COPY_BOOL(operatingEnabled); COPY(onMinutes); COPY(offMinutes);
    if (HAVE(specialDates)) {
        for (int i = 0; i < MAX_DATES; i++) {
            config.specialDates[i].month = old.specialDates[i].month;
            config.specialDates[i].day = old.specialDates[i].day;
            copyText(config.specialDates[i].colour, sizeof(config.specialDates[i].colour), old.specialDates[i].colour);
        }
    }
    #undef HAVE
    #undef COPY
    #undef COPY_BOOL
    #undef COPY_TEXT
}

// Puts every number back within its limits and every text safely ended
static void tidy(ConfigSettings &config) {
    for (size_t i = 0; i < kSettingCount; i++) {
        const SettingDesc &d = kSettings[i];
        if (!d.key) continue;
        if (d.kind == KIND_TEXT) reinterpret_cast<char *>(fieldOf(config, d))[d.size - 1] = '\0';
        else if (d.kind != KIND_FLAG) writeNumber(config, d, readNumber(config, d));
    }
    config.clockEnabled = true;
    cleanWidths(config);
    for (SpecialDate &d : config.specialDates) cleanDate(d);
}

// ---------------------------------------------------------------------------
// Saving and loading
// ---------------------------------------------------------------------------
void saveSettings(SettingsStore &store, const ConfigSettings &config) {
    for (size_t i = 0; i < kSettingCount; i++) {
        const SettingDesc &d = kSettings[i];
        if (!d.key) continue;
        switch (d.kind) {
            case KIND_TEXT: store.putText(d.key, reinterpret_cast<const char *>(fieldOf(config, d))); break;
            case KIND_FLOAT: store.putFloat(d.key, (float)readNumber(config, d)); break;
            default: store.putInt(d.key, (long)lround(readNumber(config, d))); break;
        }
    }
    for (int i = 0; i < MAX_DATES; i++) {
        char key[8], text[32];
        dateKey(i, key, sizeof(key));
        snprintf(text, sizeof(text), "%d,%d,%s,%d", config.specialDates[i].month, config.specialDates[i].day,
                 config.specialDates[i].colour, config.specialDates[i].year);
        store.putText(key, text);
    }
}

// Versions before 0.25 had one brightness for the moon and the hands. The hands start with
// that, so an updated clock looks the same as before
static void fillHandBrightness(SettingsStore &store, ConfigSettings &config) {
    if (!store.has("brHandDay")) config.brightnessHandsDay = config.brightnessDay;
    if (!store.has("brHandNight")) config.brightnessHandsNight = config.brightnessNight;
}

void loadSettings(SettingsStore &store, ConfigSettings &config) {
    setDefaultSettings(config);

    // Older versions saved everything as one block under "config"
    if (store.has("config")) {
        LegacyConfig old;
        memset(&old, 0, sizeof(old));
        size_t len = store.getBlob("config", &old, sizeof(old));
        if (isKnownLegacySize(len)) migrateLegacy(old, len, config);
        fillHandBrightness(store, config);
        tidy(config);
        saveSettings(store, config);
        store.remove("config");
        return;
    }

    for (size_t i = 0; i < kSettingCount; i++) {
        const SettingDesc &d = kSettings[i];
        if (!d.key || !store.has(d.key)) continue;
        switch (d.kind) {
            case KIND_TEXT: store.getText(d.key, reinterpret_cast<char *>(fieldOf(config, d)), d.size); break;
            case KIND_FLOAT: writeNumber(config, d, store.getFloat(d.key, (float)d.defaultNumber)); break;
            default: writeNumber(config, d, (double)store.getInt(d.key, (long)d.defaultNumber)); break;
        }
    }
    fillHandBrightness(store, config);
    for (int i = 0; i < MAX_DATES; i++) {
        char key[8], text[32], colour[8];
        dateKey(i, key, sizeof(key));
        int month = 0, day = 0, year = 0;
        // saved as "month,day,#colour,year"; older versions had no year (every year)
        if (store.getText(key, text, sizeof(text)) && sscanf(text, "%d,%d,%7[^,],%d", &month, &day, colour, &year) >= 3) {
            config.specialDates[i].month = month;
            config.specialDates[i].day = day;
            config.specialDates[i].year = year;
            copyText(config.specialDates[i].colour, sizeof(config.specialDates[i].colour), colour);
        }
    }
    tidy(config);
}

// ---------------------------------------------------------------------------
// Web page
// ---------------------------------------------------------------------------
void applySettingsJson(JsonObject json, ConfigSettings &config) {
    for (size_t i = 0; i < kSettingCount; i++) {
        const SettingDesc &d = kSettings[i];
        if (!d.fromWeb) continue;
        JsonVariant v = json[d.name];
        if (v.isNull()) continue;
        switch (d.kind) {
            case KIND_TEXT:
                if (v.is<const char *>()) copyText(reinterpret_cast<char *>(fieldOf(config, d)), d.size, v.as<const char *>());
                break;
            case KIND_BOOL:
            case KIND_FLAG:
                if (v.is<bool>()) writeNumber(config, d, v.as<bool>() ? 1 : 0);
                break;
            default:
                if (v.is<double>()) writeNumber(config, d, v.as<double>());
                break;
        }
    }
    cleanWidths(config);
    if (json["dates"].is<JsonArray>()) {
        JsonArray dates = json["dates"].as<JsonArray>();
        for (int i = 0; i < MAX_DATES; i++) {
            JsonVariant entry = dates[i];
            config.specialDates[i].month = entry["m"] | 0;
            config.specialDates[i].day = entry["d"] | 0;
            config.specialDates[i].year = entry["y"] | 0;
            copyText(config.specialDates[i].colour, sizeof(config.specialDates[i].colour), entry["c"] | kDefaultDateColour);
            cleanDate(config.specialDates[i]);
        }
    }
}

void settingsToJson(const ConfigSettings &config, JsonObject json) {
    for (size_t i = 0; i < kSettingCount; i++) {
        const SettingDesc &d = kSettings[i];
        if (!d.toWeb) continue;
        switch (d.kind) {
            case KIND_TEXT: json[d.name] = reinterpret_cast<const char *>(fieldOf(config, d)); break;
            case KIND_BOOL:
            case KIND_FLAG: json[d.name] = readNumber(config, d) != 0; break;
            case KIND_FLOAT: json[d.name] = (float)readNumber(config, d); break;
            default: json[d.name] = (int)readNumber(config, d); break;
        }
    }
    JsonArray dates = json.createNestedArray("dates");
    for (int i = 0; i < MAX_DATES; i++) {
        JsonObject entry = dates.createNestedObject();
        entry["m"] = config.specialDates[i].month;
        entry["d"] = config.specialDates[i].day;
        entry["y"] = config.specialDates[i].year;
        entry["c"] = config.specialDates[i].colour;
    }
}
