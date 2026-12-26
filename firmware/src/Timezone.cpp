#include <time.h>
#include <stdlib.h>
#include "ClockParts.h"
#include "ClockInbox.h"
#include "Weather.h"
#include "TimeUtil.h"

// Keeps every local time in step with the chosen location, including
// summer time. The offset is looked up every 15 minutes and remembered, so it
// also survives a restart with no internet
void updateTimezone() {
    static unsigned long last = 0;
    if (millis() - last < 2000) return;
    last = millis();

    int offset;
    if (!weatherTimezone(offset) || offset == config.tzOffsetMinutes) return;
    inbox.changeSettings([offset](ConfigSettings &settings) { settings.tzOffsetMinutes = offset; });
    char tz[24];
    makeTimezone(offset, tz, sizeof(tz));
    setenv("TZ", tz, 1);
    tzset();
    // the main loop now collects the change, saves it and redraws with the new local time
}
