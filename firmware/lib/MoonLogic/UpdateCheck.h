#ifndef UPDATE_CHECK_H
#define UPDATE_CHECK_H

// Checks used by the wireless firmware update. No Arduino code, so they can be tested.

#include <stddef.h>
#include <stdint.h>

enum FirmwareCheck { FW_OK = 0, FW_TOO_SHORT, FW_NOT_IMAGE, FW_WRONG_CHIP, FW_NOT_APP };

// Looks at the first bytes of an uploaded file and says whether it is a program
// for this board (an ESP32-C3 application, not a full installer image or a file
// for another chip). Needs at least 48 bytes.
FirmwareCheck checkFirmwareStart(const uint8_t *data, size_t len);
const char *firmwareCheckMessage(FirmwareCheck result);

// The update password: 6 to 32 visible characters, no spaces (it travels in a web header).
bool passwordAcceptable(const char *text);
// Compares two passwords without stopping at the first difference.
bool passwordsMatch(const char *a, const char *b);

// Locks the update out for a minute after five wrong passwords.
struct LoginGuard {
    int failures = 0;
    bool isLocked = false;
    unsigned long lockedUntil = 0;
    bool locked(unsigned long now);
    void fail(unsigned long now);
    void ok();
};

#endif
