#ifndef TIME_UTIL_H
#define TIME_UTIL_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Small helpers shared by the clock and the effects. No Arduino code in here,
// so they can be tested on a computer.

// True if `value` is from `from` up to, but not including, `to`. The range may
// wrap round (for example 1380 to 420 for 23:00 to 07:00). from == to is empty.
inline bool inWindow(int value, int from, int to) {
    return (from <= to) ? (value >= from && value < to) : (value >= from || value < to);
}

// The same, but `to` is included too. Used for whole hours (first to last hour).
inline bool inHoursInclusive(int hour, int from, int to) {
    return (from <= to) ? (hour >= from && hour <= to) : (hour >= from || hour <= to);
}

// A different number for every minute of every day. Remember the last one to tell whether
// something has already happened this minute: the time alone would look the same tomorrow.
inline long minuteStamp(const struct tm &t) {
    return (t.tm_year * 366L + t.tm_yday) * 1440L + t.tm_hour * 60 + t.tm_min;
}

// Brings any position, however far past either end, back onto a ring of LEDs
inline int ringIndex(int position, int count) {
    int i = position % count;
    return i < 0 ? i + count : i;
}

// Number of LEDs between two positions on a ring
inline int circularDistance(int a, int b, int count) {
    int d = abs(a - b);
    return d < count - d ? d : count - d;
}

// True if LED i is one of the LEDs the clock hands cover. The hour hand covers
// 2 LEDs each side of its centre (when it sits under the minute hand), the minute
// hand 1. A negative hand position means that hand is not drawn.
inline bool nearHand(int i, int count, int hourLED, int minuteLED) {
    return hourLED >= 0 && (circularDistance(i, hourLED, count) <= 2 ||
                            circularDistance(i, minuteLED, count) <= 1);
}

// Builds the standard text for a fixed time zone offset. In this format the sign
// is reversed, so one hour east of UTC is "UTC-1:00".
inline void makeTimezone(int offsetMinutes, char *out, size_t size) {
    int minutes = abs(offsetMinutes);
    snprintf(out, size, "UTC%s%d:%02d", offsetMinutes >= 0 ? "-" : "+", minutes / 60, minutes % 60);
}

// Breaks a time into local or UTC parts. The functions have different names on
// Windows and on the clock, so this hides the difference.
inline void localTimeOf(time_t t, struct tm &out) {
#if defined(_WIN32)
    localtime_s(&out, &t);
#else
    localtime_r(&t, &out);
#endif
}
inline void utcTimeOf(time_t t, struct tm &out) {
#if defined(_WIN32)
    gmtime_s(&out, &t);
#else
    gmtime_r(&t, &out);
#endif
}

#endif
