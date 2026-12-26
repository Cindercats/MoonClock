#ifndef SCHEDULE_H
#define SCHEDULE_H

#include "TimeUtil.h"

// One answer to "may this effect play by itself now?", used by the chime, the dates, the
// rain and snow, and the pagan days. No Arduino code, so it can be tested.

struct Moment {
    bool known = false;       // false until the real time has been found out
    bool manual = false;      // manual time is on, so nothing plays by itself
    struct tm local = {};     // the real local time
    float brightness = 0;     // of the clock at that time, 0 to 1
};

// True if effects may play by themselves in these hours (the last hour is included)
inline bool mayPlay(const Moment &m, int fromHour, int toHour) {
    return m.known && !m.manual && m.brightness > 0.0f && inHoursInclusive(m.local.tm_hour, fromHour, toHour);
}

// Each effect has one of these, so that it plays only once in any minute
class Schedule {
public:
    // rightMinute: this is one of the minutes the effect plays in
    bool due(const Moment &m, bool rightMinute, int fromHour, int toHour) const {
        return rightMinute && minuteStamp(m.local) != last && mayPlay(m, fromHour, toHour);
    }
    // Call when the effect starts
    void played(const Moment &m) { last = minuteStamp(m.local); }

private:
    long last = -1;
};

#endif
