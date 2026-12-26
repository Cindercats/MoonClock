#include <Update.h>
#include "ClockInbox.h"
#include "FirmwareUpdate.h"
#include "PrefsStore.h"
#include "UpdateCheck.h"

// Installing a new program from the web page. Nothing can be installed until an
// update password has been set, and every upload must send it. The new program
// is written to the spare program slot and only used once it is complete and
// checked, so a failed or interrupted upload leaves the clock running as before.
// The settings are kept: they live in a different part of the flash memory.

static const char *const PW_KEY = "updPw";
static LoginGuard guard;
static AsyncWebServerRequest *uploader = nullptr;  // the request writing an update, if any

static bool installed = false;  // a new program is in place and the clock is about to restart

// How an upload ended. Each request keeps its own, so one cannot disturb another.
struct UploadResult { int status; const char *message; };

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

// Checks the password sent with a request. Returns nullptr if it is right, otherwise what
// to tell the user. Five wrong ones lock it for a minute, wherever they were tried.
static const char *passwordProblem(AsyncWebServerRequest *request, int &status) {
    unsigned long now = millis();
    char pw[40];
    if (guard.locked(now)) { status = 429; return "Too many wrong passwords. Wait a minute and try again"; }
    if (!loadPassword(pw, sizeof(pw))) { status = 403; return "No update password is set yet. Set one first"; }
    if (!passwordsMatch(pw, request->header("X-Update-Password").c_str())) {
        guard.fail(now);
        status = 401;
        return "Wrong password";
    }
    guard.ok();
    return nullptr;
}

static void sendError(AsyncWebServerRequest *request, int status, const char *message) {
    request->send(status, "application/json", String("{\"status\":\"error\",\"message\":\"") + message + "\"}");
}

bool requireUpdatePassword(AsyncWebServerRequest *request) {
    int status = 0;
    const char *problem = passwordProblem(request, status);
    if (problem) sendError(request, status, problem);
    return !problem;
}

static void finish(AsyncWebServerRequest *request, int status, const char *message) {
    UploadResult *result = (UploadResult *)malloc(sizeof(UploadResult));
    if (!result) return;
    *result = { status, message };
    request->_tempObject = result;  // the web server frees it with the request
}

static void onUpload(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    if (request->_tempObject) return;  // already finished or refused: ignore the rest of the file
    if (index == 0) {
        if (uploader || installed) { finish(request, 409, "Another update is already running"); return; }
        int status = 0;
        const char *problem = passwordProblem(request, status);
        if (problem) { finish(request, status, problem); return; }
        FirmwareCheck check = checkFirmwareStart(data, len);
        if (check != FW_OK) { finish(request, 400, firmwareCheckMessage(check)); return; }
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { finish(request, 500, "The clock could not start the update"); return; }
        uploader = request;
        // if the page goes away part-way, throw the half-written program away
        request->onDisconnect([request]() {
            if (uploader == request) {
                Update.abort();
                uploader = nullptr;
            }
        });
    }
    if (request != uploader) return;
    if (Update.write(data, len) != len) {
        Update.abort();
        uploader = nullptr;
        finish(request, 500, "Writing to the clock failed");
        return;
    }
    if (final) {
        uploader = nullptr;
        if (Update.end(true)) finish(request, 200, "ok");
        else finish(request, 400, "The file was damaged or incomplete");
    }
}

static void onUploadFinished(AsyncWebServerRequest *request) {
    const UploadResult *result = (const UploadResult *)request->_tempObject;
    if (result && result->status == 200) {
        request->send(200, "application/json", "{\"status\":\"ok\"}");
        installed = true;
        inbox.ask(ASK_RESTART);  // done after this reply has gone
        return;
    }
    if (result) sendError(request, result->status, result->message);
    else sendError(request, 400, "No file was received");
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
