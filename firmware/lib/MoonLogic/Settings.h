#ifndef SETTINGS_H
#define SETTINGS_H

#include <stddef.h>
#include <ArduinoJson.h>
#include "Config.h"

// Saving, loading and sharing settings with the web page.
//
// Every setting is described ONCE, in the table at the top of Settings.cpp: its
// name on the web page, the key it is saved under, its limits and its default.
// To add a setting: add the field to ConfigSettings (Config.h), add one line to
// that table, and add the control to the web page. Nothing else is needed.

// Where settings are saved. The clock uses flash memory (PrefsStore.h); the tests
// use a copy in memory.
class SettingsStore {
public:
    virtual ~SettingsStore() {}
    virtual bool has(const char *key) = 0;
    virtual long getInt(const char *key, long fallback) = 0;
    virtual float getFloat(const char *key, float fallback) = 0;
    virtual size_t getText(const char *key, char *out, size_t size) = 0;   // length, 0 if missing
    virtual size_t getBlob(const char *key, void *out, size_t maxLen) = 0; // length, 0 if missing or too big
    virtual void putInt(const char *key, long value) = 0;
    virtual void putFloat(const char *key, float value) = 0;
    virtual void putText(const char *key, const char *value) = 0;
    virtual void remove(const char *key) = 0;
    virtual void clear() = 0;
};

enum SettingKind { KIND_INT, KIND_BOOL, KIND_FLOAT, KIND_TEXT, KIND_FLAG };

struct SettingDesc {
    const char *name;     // name in the web page's data
    const char *key;      // name it is saved under (15 characters at most); nullptr = not saved by itself
    SettingKind kind;
    size_t offset;        // where the field is inside ConfigSettings
    size_t size;          // size of the field
    double minimum;       // limits for numbers
    double maximum;
    double defaultNumber; // default for numbers, booleans and flags
    const char *defaultText;
    int mask;             // KIND_FLAG: the bit within the int field
    bool fromWeb;         // the web page may change it
    bool toWeb;           // the web page is sent it
};

// The table, for tests
const SettingDesc *settingDescriptors(size_t &count);

// Names the web page reads that Network.cpp adds itself (not stored settings)
extern const char *const kRuntimeConfigFields[];

void setDefaultSettings(ConfigSettings &config);

// Loads everything. Settings saved by older versions as one block are moved to
// the new storage the first time.
void loadSettings(SettingsStore &store, ConfigSettings &config);
void saveSettings(SettingsStore &store, const ConfigSettings &config);

// Applies what the web page sent. Unknown names, wrong types and nulls are
// ignored, and numbers are kept within their limits.
void applySettingsJson(JsonObject json, ConfigSettings &config);

// Adds every setting the web page needs to read
void settingsToJson(const ConfigSettings &config, JsonObject json);

#endif
