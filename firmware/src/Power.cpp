#include <time.h>
#include "ClockParts.h"
#include "Effects.h"
#include "TimeUtil.h"

bool clockPower = true;
static int powerRequest = -1;      // 0 = off, 1 = on, -1 = nothing

void requestPower(bool on) { powerRequest = on ? 1 : 0; }

// Decides each second whether the clock should be on. The schedule is
// followed, and the web page's button overrides it until the schedule next changes
void updatePower(unsigned long now) {
    static unsigned long last = 0;
    static int overrideState = -1;    // -1 = follow the schedule
    static bool overrideBase = true;  // what the schedule said when the button was used
    if (now - last < 1000) return;
    last = now;

    bool scheduled = true;
    struct tm t = {};
    if (config.operatingEnabled && getLocalTime(&t, 10)) {
        int minutes = t.tm_hour * 60 + t.tm_min;
        int on = config.onMinutes, off = config.offMinutes;
        if (on != off) {
            scheduled = inWindow(minutes, on, off);
        }
    }

    int request = powerRequest;
    if (request >= 0) {
        powerRequest = -1;
        overrideState = request;
        overrideBase = scheduled;
    }
    if (overrideState >= 0 && scheduled != overrideBase) overrideState = -1;  // schedule took over again

    bool wantOn = (overrideState >= 0) ? (overrideState == 1) : scheduled;
    if (wantOn != clockPower) {
        clockPower = wantOn;
        if (!wantOn) {
            setTimer(0);                                  // stop any timer
            stopClockChange();
            FastLED.clear();
            memset(clockFrame, 0, sizeof(clockFrame));    // so it fades in when switched on
        } else {
            shouldRedraw = true;
        }
    }
    if (!clockPower) FastLED.show();  // keeps the ring dark
}
