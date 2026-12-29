#include <unity.h>
#include <map>
#include <string>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <exception>
#include <signal.h>
#include <stdlib.h>
#include "Settings.h"
#include "LegacyConfig.h"

#define PROGMEM
#include "../../include/WebInterface.h"  // the web page, to check it against the settings table

void setUp(void) {}
void tearDown(void) {}

// A copy of flash memory, kept in RAM
class MemoryStore : public SettingsStore {
public:
    std::map<std::string, long> ints;
    std::map<std::string, float> floats;
    std::map<std::string, std::string> texts;
    std::map<std::string, std::vector<unsigned char>> blobs;

    bool has(const char *k) override { return ints.count(k) || floats.count(k) || texts.count(k) || blobs.count(k); }
    long getInt(const char *k, long fallback) override { return ints.count(k) ? ints[k] : fallback; }
    float getFloat(const char *k, float fallback) override { return floats.count(k) ? floats[k] : fallback; }
    size_t getText(const char *k, char *out, size_t size) override {
        if (!texts.count(k)) return 0;
        strncpy(out, texts[k].c_str(), size - 1);
        out[size - 1] = 0;
        return strlen(out);
    }
    size_t getBlob(const char *k, void *out, size_t maxLen) override {
        if (!blobs.count(k) || blobs[k].size() > maxLen) return 0;
        memcpy(out, blobs[k].data(), blobs[k].size());
        return blobs[k].size();
    }
    void putInt(const char *k, long v) override { ints[k] = v; }
    void putFloat(const char *k, float v) override { floats[k] = v; }
    void putText(const char *k, const char *v) override { texts[k] = v; }
    void remove(const char *k) override { ints.erase(k); floats.erase(k); texts.erase(k); blobs.erase(k); }
    void clear() override { ints.clear(); floats.clear(); texts.clear(); blobs.clear(); }
};

static std::string toJsonText(const ConfigSettings &c) {
    StaticJsonDocument<4096> doc;
    settingsToJson(c, doc.to<JsonObject>());
    std::string out;
    serializeJson(doc, out);
    return out;
}

static void apply(ConfigSettings &c, const char *json) {
    StaticJsonDocument<4096> doc;
    DeserializationError err = deserializeJson(doc, json);
    TEST_ASSERT_TRUE(!err);
    applySettingsJson(doc.as<JsonObject>(), c);
}

// --- defaults -------------------------------------------------------------

void test_defaults() {
    ConfigSettings c;
    setDefaultSettings(c);
    TEST_ASSERT_EQUAL_STRING("", c.wifiSsid);
    TEST_ASSERT_EQUAL_STRING("#FF0000", c.colorHour);
    TEST_ASSERT_EQUAL_STRING("#00FF00", c.colorMinute);
    TEST_ASSERT_EQUAL_INT(198, c.ledCount);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, c.brightnessDay);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.1, c.brightnessNight);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 51.5, c.latitude);
    TEST_ASSERT_EQUAL_INT(EFFECT_STARS, c.effectFlags);
    TEST_ASSERT_EQUAL_INT(8, c.chimeFromHour);
    TEST_ASSERT_EQUAL_INT(22, c.chimeToHour);
    TEST_ASSERT_EQUAL_INT(50, c.rainThreshold);
    TEST_ASSERT_FALSE(c.operatingEnabled);
    TEST_ASSERT_TRUE(c.displayTime);
    TEST_ASSERT_TRUE(c.clockEnabled);
    TEST_ASSERT_EQUAL_INT(0, c.specialDates[0].month);
}

// --- the table itself -------------------------------------------------------

void test_table_keysAreValid() {
    size_t count;
    const SettingDesc *table = settingDescriptors(count);
    std::map<std::string, int> keys, names;
    for (size_t i = 0; i < count; i++) {
        names[table[i].name]++;
        TEST_ASSERT_TRUE(names[table[i].name] == 1);  // every web name is used once
        if (!table[i].key) continue;
        TEST_ASSERT_TRUE(strlen(table[i].key) <= 15);  // flash memory's limit
        keys[table[i].key]++;
        TEST_ASSERT_TRUE(keys[table[i].key] == 1);
    }
    for (int i = 0; i < MAX_DATES; i++) {
        char key[16];
        snprintf(key, sizeof(key), "date%d", i);
        TEST_ASSERT_TRUE(keys.count(key) == 0);  // not taken by another setting
    }
    TEST_ASSERT_TRUE(keys.count("config") == 0);  // reserved for the old block
}

void test_table_everyFlagBitIsUnique() {
    size_t count;
    const SettingDesc *table = settingDescriptors(count);
    int seen = 0;
    for (size_t i = 0; i < count; i++) {
        if (table[i].kind != KIND_FLAG) continue;
        TEST_ASSERT_TRUE(table[i].mask != 0 && (seen & table[i].mask) == 0);
        seen |= table[i].mask;
    }
}

void test_table_defaultsAreWithinLimits() {
    size_t count;
    const SettingDesc *table = settingDescriptors(count);
    for (size_t i = 0; i < count; i++) {
        const SettingDesc &d = table[i];
        if (!d.key || d.kind == KIND_TEXT || d.kind == KIND_BOOL || d.kind == KIND_FLAG) continue;
        TEST_ASSERT_TRUE(d.defaultNumber >= d.minimum && d.defaultNumber <= d.maximum);
    }
}

// --- saving and loading ---------------------------------------------------------

void test_saveThenLoad_givesTheSameSettings() {
    ConfigSettings a;
    setDefaultSettings(a);
    strcpy(a.wifiSsid, "Home Network");
    strcpy(a.wifiPassword, "secret pass");
    strcpy(a.colorMoon, "#ABCDEF");
    a.ledCount = 150;
    a.brightnessNight = 0.25f;
    a.latitude = 55.86f;
    a.longitude = -4.25f;
    a.tzOffsetMinutes = 330;
    a.useManualDayNight = true;
    a.dayStartMinutes = 480;
    a.effectFlags = EFFECT_STARS | EFFECT_CHIME | EFFECT_RAIN;
    a.operatingEnabled = true;
    a.onMinutes = 420;
    a.offMinutes = 1410;
    a.specialDates[1].month = 12;
    a.specialDates[1].day = 25;
    strcpy(a.specialDates[1].colour, "#123456");

    MemoryStore store;
    saveSettings(store, a);
    ConfigSettings b;
    loadSettings(store, b);

    TEST_ASSERT_EQUAL_STRING(toJsonText(a).c_str(), toJsonText(b).c_str());
    TEST_ASSERT_EQUAL_STRING("secret pass", b.wifiPassword);
    TEST_ASSERT_EQUAL_INT(12, b.specialDates[1].month);
    TEST_ASSERT_EQUAL_STRING("#123456", b.specialDates[1].colour);
}

void test_loadFromEmptyStore_givesDefaults() {
    MemoryStore store;
    ConfigSettings c, d;
    loadSettings(store, c);
    setDefaultSettings(d);
    TEST_ASSERT_EQUAL_STRING(toJsonText(d).c_str(), toJsonText(c).c_str());
}

void test_eachSettingIsSavedOnItsOwn() {
    // changing one saved value changes only that setting
    MemoryStore store;
    ConfigSettings a;
    setDefaultSettings(a);
    saveSettings(store, a);
    store.ints["rainPct"] = 80;
    ConfigSettings b;
    loadSettings(store, b);
    TEST_ASSERT_EQUAL_INT(80, b.rainThreshold);
    TEST_ASSERT_EQUAL_INT(a.rainEveryMinutes, b.rainEveryMinutes);
}

void test_loadKeepsSavedValuesWithinLimits() {
    MemoryStore store;
    ConfigSettings a;
    setDefaultSettings(a);
    saveSettings(store, a);
    store.ints["ledCount"] = 5000;
    store.ints["rainSecs"] = -4;
    store.floats["brNight"] = 7.0f;
    ConfigSettings b;
    loadSettings(store, b);
    TEST_ASSERT_EQUAL_INT(NUM_LEDS, b.ledCount);
    TEST_ASSERT_EQUAL_INT(3, b.rainSeconds);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, b.brightnessNight);
}

void test_handBrightness_startsAsTheOldSharedBrightness() {
    // a clock that was last saved before the hands had a brightness of their own
    MemoryStore store;
    ConfigSettings a, b;
    setDefaultSettings(a);
    a.brightnessDay = 0.6f;
    a.brightnessNight = 0.0f;
    saveSettings(store, a);
    store.remove("brHandDay");
    store.remove("brHandNight");
    loadSettings(store, b);
    TEST_ASSERT_EQUAL_FLOAT(0.6f, b.brightnessHandsDay);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, b.brightnessHandsNight);
    TEST_ASSERT_FALSE(b.secondHand);

    // once saved, each goes its own way
    b.brightnessHandsNight = 0.3f;
    b.brightnessDay = 0.9f;
    saveSettings(store, b);
    loadSettings(store, a);
    TEST_ASSERT_EQUAL_FLOAT(0.6f, a.brightnessHandsDay);
    TEST_ASSERT_EQUAL_FLOAT(0.3f, a.brightnessHandsNight);
    TEST_ASSERT_EQUAL_FLOAT(0.9f, a.brightnessDay);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, a.brightnessNight);
}

void test_badDateIsIgnoredOnLoad() {
    MemoryStore store;
    ConfigSettings a;
    setDefaultSettings(a);
    saveSettings(store, a);
    store.texts["date2"] = "garbage";
    store.texts["date3"] = "13,40,#FF0000";
    ConfigSettings b;
    loadSettings(store, b);
    TEST_ASSERT_EQUAL_INT(0, b.specialDates[2].month);
    TEST_ASSERT_EQUAL_INT(0, b.specialDates[3].month);  // month 13 is not a month
}

// --- settings saved by earlier versions ----------------------------------------------

static void fillLegacy(LegacyConfig &old) {
    memset(&old, 0, sizeof(old));
    strcpy(old.wifiSsid, "OldNet");
    strcpy(old.wifiPassword, "oldpass");
    old.testHour = 9;
    old.testMinute = 30;
    old.useManualTime = true;
    strcpy(old.colorHour, "#111111");
    strcpy(old.colorMinute, "#222222");
    strcpy(old.colorMoon, "#333333");
    old.brightnessDay = 0.8f;
    old.brightnessNight = 0.2f;
    old.moonPhase = 0.3f;
    old.useManualMoonPhase = true;
    old.displayTime = false;
    old.latitude = 40.0f;
    old.longitude = -74.0f;
    old.moonArcAngleOffset = 45.0f;
    old.ledCount = 180;
    old.useManualDayNight = true;
    old.dayStartMinutes = 500;
    old.nightStartMinutes = 1100;
    old.useManualArcAngle = true;
    old.effectFlags = EFFECT_STARS | EFFECT_GLOW;
    old.chimeFromHour = 9;
    old.chimeToHour = 21;
    old.specialDates[0].month = 5;
    old.specialDates[0].day = 5;
    strcpy(old.specialDates[0].colour, "#00FFAA");
    old.rainThreshold = 70;
    old.rainEveryMinutes = 20;
    old.rainSeconds = 12;
    old.operatingEnabled = 1;
    old.onMinutes = 360;
    old.offMinutes = 1320;
    old.tzOffsetMinutes = 60;
}

static void storeLegacy(MemoryStore &store, const LegacyConfig &old, size_t len) {
    const unsigned char *p = reinterpret_cast<const unsigned char *>(&old);
    store.blobs["config"] = std::vector<unsigned char>(p, p + len);
}

void test_migrate_latestOldVersion_keepsEverything() {
    LegacyConfig old;
    fillLegacy(old);
    MemoryStore store;
    storeLegacy(store, old, sizeof(old));
    ConfigSettings c;
    loadSettings(store, c);
    TEST_ASSERT_EQUAL_STRING("OldNet", c.wifiSsid);
    TEST_ASSERT_EQUAL_STRING("oldpass", c.wifiPassword);
    TEST_ASSERT_EQUAL_INT(9, c.testHour);
    TEST_ASSERT_TRUE(c.useManualTime);
    TEST_ASSERT_EQUAL_STRING("#333333", c.colorMoon);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.8, c.brightnessDay);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.8, c.brightnessHandsDay);  // the hands shared the moon's
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.2, c.brightnessHandsNight);
    TEST_ASSERT_FALSE(c.displayTime);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 40.0, c.latitude);
    TEST_ASSERT_EQUAL_INT(180, c.ledCount);
    TEST_ASSERT_EQUAL_INT(500, c.dayStartMinutes);
    TEST_ASSERT_TRUE(c.useManualArcAngle);
    TEST_ASSERT_EQUAL_INT(EFFECT_STARS | EFFECT_GLOW, c.effectFlags);
    TEST_ASSERT_EQUAL_INT(21, c.chimeToHour);
    TEST_ASSERT_EQUAL_INT(5, c.specialDates[0].month);
    TEST_ASSERT_EQUAL_STRING("#00FFAA", c.specialDates[0].colour);
    TEST_ASSERT_EQUAL_INT(70, c.rainThreshold);
    TEST_ASSERT_EQUAL_INT(12, c.rainSeconds);
    TEST_ASSERT_TRUE(c.operatingEnabled);
    TEST_ASSERT_EQUAL_INT(1320, c.offMinutes);
    TEST_ASSERT_EQUAL_INT(60, c.tzOffsetMinutes);
}

void test_migrate_removesTheOldBlockAndSavesTheNewKeys() {
    LegacyConfig old;
    fillLegacy(old);
    MemoryStore store;
    storeLegacy(store, old, sizeof(old));
    ConfigSettings c;
    loadSettings(store, c);
    TEST_ASSERT_FALSE(store.has("config"));
    TEST_ASSERT_TRUE(store.has("wifiSsid"));
    TEST_ASSERT_EQUAL_INT(70, store.ints["rainPct"]);
    // and a second start reads the new keys and gets the same settings
    ConfigSettings again;
    loadSettings(store, again);
    TEST_ASSERT_EQUAL_STRING(toJsonText(c).c_str(), toJsonText(again).c_str());
}

void test_migrate_everyEarlierVersionKeepsItsSettingsAndDefaultsTheRest() {
    LegacyConfig old;
    fillLegacy(old);
    // the size of the saved block at each earlier version, and the first setting it did not have
    struct Case { size_t len; const char *firstMissing; };
    Case cases[] = {
        {offsetof(LegacyConfig, useManualDayNight), "dayNight"},
        {offsetof(LegacyConfig, useManualArcAngle), "arc"},
        {offsetof(LegacyConfig, effectFlags), "effects"},
        {offsetof(LegacyConfig, chimeFromHour), "chime"},
        {offsetof(LegacyConfig, specialDates), "dates"},
        {offsetof(LegacyConfig, rainThreshold), "rain"},
        {offsetof(LegacyConfig, operatingEnabled), "operating"},
        {offsetof(LegacyConfig, tzOffsetMinutes), "timezone"},
    };
    for (const Case &k : cases) {
        MemoryStore store;
        storeLegacy(store, old, k.len);
        ConfigSettings c;
        loadSettings(store, c);
        // the original settings always survive
        TEST_ASSERT_EQUAL_STRING("OldNet", c.wifiSsid);
        TEST_ASSERT_EQUAL_INT(180, c.ledCount);
        // settings that version did not have take their defaults
        std::string what = k.firstMissing;
        if (what == "dayNight") TEST_ASSERT_EQUAL_INT(360, c.dayStartMinutes);
        if (what == "arc") TEST_ASSERT_FALSE(c.useManualArcAngle);
        if (what == "effects") TEST_ASSERT_EQUAL_INT(EFFECT_STARS, c.effectFlags);
        if (what == "chime") TEST_ASSERT_EQUAL_INT(8, c.chimeFromHour);
        if (what == "dates") TEST_ASSERT_EQUAL_INT(0, c.specialDates[0].month);
        if (what == "rain") TEST_ASSERT_EQUAL_INT(50, c.rainThreshold);
        if (what == "operating") TEST_ASSERT_FALSE(c.operatingEnabled);
        if (what == "timezone") TEST_ASSERT_EQUAL_INT(0, c.tzOffsetMinutes);
        // and what the earlier version had is kept
        if (what == "timezone") TEST_ASSERT_TRUE(c.operatingEnabled);
        if (what == "operating") TEST_ASSERT_EQUAL_INT(70, c.rainThreshold);
        if (what == "rain") TEST_ASSERT_EQUAL_STRING("#00FFAA", c.specialDates[0].colour);
        if (what == "dates") TEST_ASSERT_EQUAL_INT(21, c.chimeToHour);
        TEST_ASSERT_FALSE(store.has("config"));
    }
}

void test_migrate_unknownBlockSizeGivesDefaults() {
    LegacyConfig old;
    fillLegacy(old);
    MemoryStore store;
    storeLegacy(store, old, 123);
    ConfigSettings c, d;
    loadSettings(store, c);
    setDefaultSettings(d);
    TEST_ASSERT_EQUAL_STRING(toJsonText(d).c_str(), toJsonText(c).c_str());
    TEST_ASSERT_FALSE(store.has("config"));
}

// --- what the web page sends -------------------------------------------------------------

void test_apply_changesWhatIsSent() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"testHour\":7,\"colorHour\":\"#112233\",\"brightnessDay\":0.5,\"useManualTime\":true}");
    TEST_ASSERT_EQUAL_INT(7, c.testHour);
    TEST_ASSERT_EQUAL_STRING("#112233", c.colorHour);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.5, c.brightnessDay);
    TEST_ASSERT_TRUE(c.useManualTime);
    TEST_ASSERT_EQUAL_INT(198, c.ledCount);  // not sent, so unchanged
}

void test_apply_keepsNumbersWithinTheirLimits() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"ledCount\":9999,\"rainSeconds\":1,\"rainEveryMinutes\":500,\"latitude\":120.5,\"chimeFromHour\":-3}");
    TEST_ASSERT_EQUAL_INT(NUM_LEDS, c.ledCount);
    TEST_ASSERT_EQUAL_INT(3, c.rainSeconds);
    TEST_ASSERT_EQUAL_INT(60, c.rainEveryMinutes);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 90.0, c.latitude);
    TEST_ASSERT_EQUAL_INT(0, c.chimeFromHour);
    apply(c, "{\"ledCount\":0}");
    TEST_ASSERT_EQUAL_INT(MIN_LED_COUNT, c.ledCount);
    // clocks are built with 60 to 255 LEDs
    apply(c, "{\"ledCount\":59}");
    TEST_ASSERT_EQUAL_INT(60, c.ledCount);
    apply(c, "{\"ledCount\":255}");
    TEST_ASSERT_EQUAL_INT(255, c.ledCount);
    apply(c, "{\"ledCount\":256}");
    TEST_ASSERT_EQUAL_INT(255, c.ledCount);
}

void test_apply_ignoresNullsWrongTypesAndUnknownNames() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"testHour\":null,\"testMinute\":\"abc\",\"useManualTime\":5,\"colorHour\":42,\"nonsense\":1}");
    TEST_ASSERT_EQUAL_INT(12, c.testHour);
    TEST_ASSERT_EQUAL_INT(0, c.testMinute);
    TEST_ASSERT_FALSE(c.useManualTime);
    TEST_ASSERT_EQUAL_STRING("#FF0000", c.colorHour);
}

void test_apply_tickBoxesSetAndClearTheirOwnBits() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"chimeEnabled\":true,\"rainEnabled\":true}");
    TEST_ASSERT_EQUAL_INT(EFFECT_STARS | EFFECT_CHIME | EFFECT_RAIN, c.effectFlags);
    apply(c, "{\"starsEnabled\":false}");
    TEST_ASSERT_EQUAL_INT(EFFECT_CHIME | EFFECT_RAIN, c.effectFlags);
    apply(c, "{\"glowEnabled\":true,\"datesEnabled\":true,\"shootingEnabled\":true,\"fullMoonEnabled\":true}");
    TEST_ASSERT_EQUAL_INT(EFFECT_CHIME | EFFECT_RAIN | EFFECT_GLOW | EFFECT_DATES | EFFECT_SHOOTING | EFFECT_FULLMOON,
                          c.effectFlags);
}

void test_handWidths_areAlwaysOneThreeOrFive() {
    ConfigSettings c;
    setDefaultSettings(c);
    TEST_ASSERT_TRUE(c.hourWidth == 3 && c.minuteWidth == 3 && c.secondWidth == 1);
    const int sent[] = { -4, 0, 1, 2, 3, 4, 5, 6, 99 }, kept[] = { 1, 1, 1, 3, 3, 5, 5, 5, 5 };
    for (int i = 0; i < 9; i++) {
        char json[80];
        snprintf(json, sizeof(json), "{\"hourWidth\":%d,\"minuteWidth\":%d,\"secondWidth\":%d}", sent[i], sent[i], sent[i]);
        apply(c, json);
        TEST_ASSERT_TRUE(c.hourWidth == kept[i] && c.minuteWidth == kept[i] && c.secondWidth == kept[i]);
    }
}

void test_apply_longTextIsCutShort() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"colorHour\":\"#12345678901234567890\"}");
    TEST_ASSERT_EQUAL_INT(7, strlen(c.colorHour));
}

void test_apply_cannotChangeThingsTheWebPageMayNotChange() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"tzOffsetMinutes\":500,\"utcOffsetMinutes\":500,\"effectFlags\":0}");
    TEST_ASSERT_EQUAL_INT(0, c.tzOffsetMinutes);
    TEST_ASSERT_EQUAL_INT(EFFECT_STARS, c.effectFlags);
}

void test_apply_specialDates() {
    ConfigSettings c;
    setDefaultSettings(c);
    apply(c, "{\"dates\":[{\"m\":12,\"d\":25,\"c\":\"#FF0000\"},{\"m\":13,\"d\":1,\"c\":\"#00FF00\"},{\"m\":2,\"d\":30}]}");
    TEST_ASSERT_EQUAL_INT(12, c.specialDates[0].month);
    TEST_ASSERT_EQUAL_INT(25, c.specialDates[0].day);
    TEST_ASSERT_EQUAL_STRING("#FF0000", c.specialDates[0].colour);
    TEST_ASSERT_EQUAL_INT(0, c.specialDates[1].month);  // month 13 is rejected
    TEST_ASSERT_EQUAL_INT(2, c.specialDates[2].month);
    TEST_ASSERT_EQUAL_STRING("#FF00FF", c.specialDates[2].colour);  // default colour
    TEST_ASSERT_EQUAL_INT(0, c.specialDates[5].month);  // dates not sent are cleared
}

void test_export_hidesThePasswordAndShowsTheRest() {
    ConfigSettings c;
    setDefaultSettings(c);
    strcpy(c.wifiPassword, "topsecret");
    strcpy(c.wifiSsid, "MyNet");
    std::string json = toJsonText(c);
    TEST_ASSERT_TRUE(json.find("topsecret") == std::string::npos);
    TEST_ASSERT_TRUE(json.find("wifiPassword") == std::string::npos);
    TEST_ASSERT_TRUE(json.find("\"wifiSsid\":\"MyNet\"") != std::string::npos);
    TEST_ASSERT_TRUE(json.find("\"utcOffsetMinutes\":0") != std::string::npos);
    TEST_ASSERT_TRUE(json.find("\"datesEnabled\":false") != std::string::npos);
}

void test_exportThenApply_changesNothing() {
    ConfigSettings a, b;
    setDefaultSettings(a);
    a.effectFlags = EFFECT_CHIME | EFFECT_GLOW;
    a.specialDates[0].month = 7;
    a.specialDates[0].day = 4;
    b = a;
    StaticJsonDocument<4096> doc;
    settingsToJson(a, doc.to<JsonObject>());
    ConfigSettings c;
    setDefaultSettings(c);
    applySettingsJson(doc.as<JsonObject>(), c);
    TEST_ASSERT_EQUAL_STRING(toJsonText(b).c_str(), toJsonText(c).c_str());
}

// --- the web page and the table must agree -----------------------------------------------------

static std::string page() { return std::string(index_html); }

// The names in the page's SETTINGS list, which it both shows and saves
static std::vector<std::string> pageSettings() {
    std::vector<std::string> names;
    std::string html = page();
    size_t pos = html.find("const SETTINGS = [");
    size_t stop = html.find("];", pos);
    if (pos == std::string::npos || stop == std::string::npos) return names;
    while ((pos = html.find('\'', pos)) < stop) {
        size_t end = html.find('\'', pos + 1);
        names.push_back(html.substr(pos + 1, end - pos - 1));
        pos = end + 1;
    }
    return names;
}

void test_webPage_onlyReadsNamesThatTheClockSends() {
    size_t count;
    const SettingDesc *table = settingDescriptors(count);
    std::map<std::string, bool> known;
    for (size_t i = 0; i < count; i++) if (table[i].toWeb) known[table[i].name] = true;
    known["dates"] = true;
    for (const char *const *f = kRuntimeConfigFields; *f; f++) known[*f] = true;

    std::string html = page();
    size_t pos = 0, checked = 0;
    while ((pos = html.find("data.", pos)) != std::string::npos) {
        pos += 5;
        size_t end = pos;
        while (end < html.size() && (isalnum((unsigned char)html[end]) || html[end] == '_')) end++;
        std::string name = html.substr(pos, end - pos);
        if (!known.count(name)) { printf("   page reads data.%s but the clock does not send it\n", name.c_str()); }
        TEST_ASSERT_TRUE(known.count(name) > 0);
        checked++;
    }
    TEST_ASSERT_TRUE(checked > 10);  // make sure the check really looked at the page
    for (const std::string &name : pageSettings()) {
        if (!known.count(name)) printf("   page shows %s but the clock does not send it\n", name.c_str());
        TEST_ASSERT_TRUE(known.count(name) > 0);
    }
}

void test_webPage_savesEverySettingItMayChange() {
    size_t count;
    const SettingDesc *table = settingDescriptors(count);
    std::map<std::string, int> listed;
    for (const std::string &name : pageSettings()) listed[name]++;
    TEST_ASSERT_TRUE(listed.size() > 30);  // make sure the list was found
    for (size_t i = 0; i < count; i++) {
        std::string name = table[i].name;
        // the Wi-Fi details have a button of their own
        int expected = table[i].fromWeb && name != "wifiSsid" && name != "wifiPassword" ? 1 : 0;
        if (listed[name] != expected) printf("   %s is in the page's list %d times, not %d\n", name.c_str(), listed[name], expected);
        TEST_ASSERT_EQUAL_INT(expected, listed[name]);
        listed.erase(name);
    }
    for (auto &extra : listed) printf("   page sends %s but the clock ignores it\n", extra.first.c_str());
    TEST_ASSERT_TRUE(listed.empty());
}

void test_webPage_everySettingHasAControl() {
    size_t count;
    const SettingDesc *table = settingDescriptors(count);
    std::string html = page();
    for (size_t i = 0; i < count; i++) {
        if (!table[i].fromWeb) continue;
        bool found = html.find(std::string("id=\"") + table[i].name + "\"") != std::string::npos;
        if (!found) printf("   no control with id %s\n", table[i].name);
        TEST_ASSERT_TRUE(found);
    }
}

// If a test ever crashes, these lines say which one, and why where Windows allows it
#define RUN(t) do { printf("  running %s\n", #t); RUN_TEST(t); } while (0)
static void onTerminate() {
    try { throw; }
    catch (const std::exception &e) { printf("\nUNCAUGHT EXCEPTION: %s\n", e.what()); }
    catch (...) { printf("\nUNCAUGHT EXCEPTION (unknown type)\n"); }
    fflush(stdout);
    exit(2);
}
static void onAbort(int) { printf("\nABORT SIGNAL\n"); fflush(stdout); exit(3); }

int main(int, char **) {
    setvbuf(stdout, nullptr, _IONBF, 0);  // show every line straight away, even if a test aborts
    std::set_terminate(onTerminate);
    signal(SIGABRT, onAbort);
    puts("test_settings: starting");
    UNITY_BEGIN();
    RUN(test_defaults);
    RUN(test_table_keysAreValid);
    RUN(test_table_everyFlagBitIsUnique);
    RUN(test_table_defaultsAreWithinLimits);
    RUN(test_saveThenLoad_givesTheSameSettings);
    RUN(test_loadFromEmptyStore_givesDefaults);
    RUN(test_eachSettingIsSavedOnItsOwn);
    RUN(test_loadKeepsSavedValuesWithinLimits);
    RUN(test_handBrightness_startsAsTheOldSharedBrightness);
    RUN(test_badDateIsIgnoredOnLoad);
    RUN(test_migrate_latestOldVersion_keepsEverything);
    RUN(test_migrate_removesTheOldBlockAndSavesTheNewKeys);
    RUN(test_migrate_everyEarlierVersionKeepsItsSettingsAndDefaultsTheRest);
    RUN(test_migrate_unknownBlockSizeGivesDefaults);
    RUN(test_apply_changesWhatIsSent);
    RUN(test_apply_keepsNumbersWithinTheirLimits);
    RUN(test_apply_ignoresNullsWrongTypesAndUnknownNames);
    RUN(test_apply_tickBoxesSetAndClearTheirOwnBits);
    RUN(test_handWidths_areAlwaysOneThreeOrFive);
    RUN(test_apply_longTextIsCutShort);
    RUN(test_apply_cannotChangeThingsTheWebPageMayNotChange);
    RUN(test_apply_specialDates);
    RUN(test_export_hidesThePasswordAndShowsTheRest);
    RUN(test_exportThenApply_changesNothing);
    RUN(test_webPage_onlyReadsNamesThatTheClockSends);
    RUN(test_webPage_savesEverySettingItMayChange);
    RUN(test_webPage_everySettingHasAControl);
    return UNITY_END();
}
