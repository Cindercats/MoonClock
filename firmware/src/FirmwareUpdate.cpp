#include <Update.h>
#include "FirmwareUpdate.h"
#include "PrefsStore.h"
#include "UpdateCheck.h"

// Installing a new program from the web page. Nothing can be installed until an
// update password has been set, and every upload must send it. The new program
// is written to the spare program slot and only used once it is complete and
// checked, so a failed or interrupted upload leaves the clock running as before.
// The settings are kept: they live in a different part of the flash memory.

extern bool shouldRestart;  // Network.cpp: loop() restarts the clock

static const char *const PW_KEY = "updPw";
static LoginGuard guard;
static bool uploading = false;      // an update is being written
static bool uploadAllowed = false;  // this upload passed the password and file checks
static bool uploadDone = false;     // written and verified
static int uploadStatus = 400;
static const char *uploadError = nullptr;

static bool loadPassword(char *out, size_t size) {
    out[0] = 0;
    PrefsStore store;
    store.getText(PW_KEY, out, size);
    return out[0] != 0;
}

bool updatePasswordSet() {
    char pw[40];
    return loadPassword(pw, sizeof(pw));
}

static void refuse(int status, const char *message) {
    uploadStatus = status;
    uploadError = message;
}

static void onUpload(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    if (index == 0) {
        uploadAllowed = false;
        uploadDone = false;
        uploadError = nullptr;
        unsigned long now = millis();
        char pw[40];
        if (uploading) { refuse(409, "Another update is already running"); return; }
        if (guard.locked(now)) { refuse(429, "Too many wrong passwords. Wait a minute and try again"); return; }
        if (!loadPassword(pw, sizeof(pw))) { refuse(403, "No update password is set yet. Set one first"); return; }
        String given = request->header("X-Update-Password");
        if (!passwordsMatch(pw, given.c_str())) {
            guard.fail(now);
            refuse(401, "Wrong password");
            return;
        }
        guard.ok();
        FirmwareCheck check = checkFirmwareStart(data, len);
        if (check != FW_OK) { refuse(400, firmwareCheckMessage(check)); return; }
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { refuse(500, "The clock could not start the update"); return; }
        uploading = true;
        uploadAllowed = true;
        // if the page goes away part-way, throw the half-written program away
        request->onDisconnect([]() {
            if (uploading) {
                Update.abort();
                uploading = false;
            }
        });
    }
    if (!uploadAllowed) return;
    if (Update.write(data, len) != len) {
        Update.abort();
        uploading = false;
        uploadAllowed = false;
        refuse(500, "Writing to the clock failed");
        return;
    }
    if (final) {
        uploadAllowed = false;
        uploading = false;
        if (Update.end(true)) uploadDone = true;
        else refuse(400, "The file was damaged or incomplete");
    }
}

static void onUploadFinished(AsyncWebServerRequest *request) {
    if (uploadDone) {
        request->send(200, "application/json", "{\"status\":\"ok\"}");
        shouldRestart = true;  // loop() restarts after this reply has gone
    } else {
        String body = String("{\"status\":\"error\",\"message\":\"") + (uploadError ? uploadError : "No file was received") + "\"}";
        request->send(uploadError ? uploadStatus : 400, "application/json", body);
    }
    uploadDone = false;
    uploadError = nullptr;
}

void initFirmwareUpdate(AsyncWebServer &server) {
    server.on("/firmware", HTTP_POST, onUploadFinished, onUpload);

    // Sets the update password. When one is already set, the current one is needed.
    server.on("/updatepw", HTTP_POST, [](AsyncWebServerRequest *request) {
        String current = request->hasParam("current", true) ? request->getParam("current", true)->value() : String();
        String fresh = request->hasParam("new", true) ? request->getParam("new", true)->value() : String();
        unsigned long now = millis();
        char pw[40];
        bool isSet = loadPassword(pw, sizeof(pw));
        if (guard.locked(now)) {
            request->send(429, "application/json", "{\"status\":\"error\",\"message\":\"Too many wrong passwords. Wait a minute and try again\"}");
            return;
        }
        if (isSet && !passwordsMatch(pw, current.c_str())) {
            guard.fail(now);
            request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"The current password is wrong\"}");
            return;
        }
        if (!passwordAcceptable(fresh.c_str())) {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Use 6 to 32 letters, numbers or symbols, with no spaces\"}");
            return;
        }
        guard.ok();
        PrefsStore store;
        store.putText(PW_KEY, fresh.c_str());
        request->send(200, "application/json", "{\"status\":\"ok\"}");
    });
}
