#include "UpdateCheck.h"
#include <string.h>

FirmwareCheck checkFirmwareStart(const uint8_t *data, size_t len) {
    if (len < 48) return FW_TOO_SHORT;
    if (data[0] != 0xE9) return FW_NOT_IMAGE;                    // every ESP image starts with 0xE9
    unsigned chip = data[12] | (data[13] << 8);                   // chip id in the image header
    if (chip != 5) return FW_WRONG_CHIP;                          // 5 = ESP32-C3
    static const uint8_t appMagic[4] = {0x32, 0x54, 0xCD, 0xAB};  // 0xABCD5432: start of an application's description
    if (memcmp(data + 0x20, appMagic, 4) != 0) return FW_NOT_APP; // a bootloader or full installer image lacks it
    return FW_OK;
}

const char *firmwareCheckMessage(FirmwareCheck result) {
    switch (result) {
        case FW_OK: return "ok";
        case FW_TOO_SHORT: return "That file is too small to be a clock update";
        case FW_NOT_IMAGE: return "That is not a firmware file";
        case FW_WRONG_CHIP: return "That firmware is for a different board";
        case FW_NOT_APP: return "That looks like the full installer file. Use MoonClock-update.bin here";
    }
    return "Bad file";
}

bool passwordAcceptable(const char *text) {
    size_t n = strlen(text);
    if (n < 6 || n > 32) return false;
    for (size_t i = 0; i < n; i++) {
        if ((uint8_t)text[i] < 0x21 || (uint8_t)text[i] > 0x7E) return false;
    }
    return true;
}

bool passwordsMatch(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    uint8_t diff = la != lb;
    for (size_t i = 0; i < la; i++) diff |= (uint8_t)(a[i] ^ (i < lb ? b[i] : 0));
    return diff == 0;
}

bool LoginGuard::locked(unsigned long now) {
    if (isLocked && (long)(now - lockedUntil) >= 0) {
        isLocked = false;
        failures = 0;
    }
    return isLocked;
}

void LoginGuard::fail(unsigned long now) {
    if (++failures >= 5) {
        isLocked = true;
        lockedUntil = now + 60000UL;
    }
}

void LoginGuard::ok() {
    failures = 0;
    isLocked = false;
}
