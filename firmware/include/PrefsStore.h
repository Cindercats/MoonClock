#ifndef PREFS_STORE_H
#define PREFS_STORE_H

#include <Preferences.h>
#include "Settings.h"

// Saves settings in the board's flash memory. Create one, use it, and let it go
// out of scope: it opens the "moonclock" area when created and closes it when
// destroyed, so only one should exist at a time.
class PrefsStore : public SettingsStore {
public:
    PrefsStore() { prefs.begin("moonclock", false); }
    ~PrefsStore() override { prefs.end(); }

    bool has(const char *key) override { return prefs.isKey(key); }
    long getInt(const char *key, long fallback) override { return prefs.getLong(key, fallback); }
    float getFloat(const char *key, float fallback) override { return prefs.getFloat(key, fallback); }
    size_t getText(const char *key, char *out, size_t size) override { return prefs.getString(key, out, size); }
    size_t getBlob(const char *key, void *out, size_t maxLen) override {
        size_t length = prefs.getBytesLength(key);
        if (length == 0 || length > maxLen) return 0;
        return prefs.getBytes(key, out, maxLen);
    }
    void putInt(const char *key, long value) override { prefs.putLong(key, value); }
    void putFloat(const char *key, float value) override { prefs.putFloat(key, value); }
    void putText(const char *key, const char *value) override { prefs.putString(key, value); }
    void remove(const char *key) override { prefs.remove(key); }
    void clear() override { prefs.clear(); }

private:
    Preferences prefs;
};

#endif
