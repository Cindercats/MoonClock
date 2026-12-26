#include <time.h>
#include <stdlib.h>
#include "ClockParts.h"
#include "Network.h"
#include "Weather.h"
#include "TimeUtil.h"

// CHANGED: keeps every local time in step with the chosen location, including
// summer time. The offset is looked up every 15 minutes and remembered, so it
// also survives a restart with no internet
void updateTimezone() {
    static unsigned long last = 0;
    if (millis() - last < 2000) return;
    last = millis();

    int offset;
    if (!weatherTimezone(offset) || offset == config.tzOffsetMinutes) return;
    config.tzOffsetMinutes = offset;
    char tz[24];
    makeTimezone(offset, tz, sizeof(tz));
    setenv("TZ", tz, 1);
    tzset();
    saveConfig(config);
    shouldRedraw = true;  // redraw with the new local time
}
