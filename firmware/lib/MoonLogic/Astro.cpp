#include "Astro.h"
#include "TimeUtil.h"
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const double LUNAR_MONTH = 29.530588861;        // the average, in days
const double FIRST_NEW_MOON = 2451550.09766;    // the one on 6 January 2000, as a Julian date
const double JULIAN_1970 = 2440587.5;

// Meeus, "Astronomical Algorithms", chapter 49, with the larger corrections. k counts months
// from the new moon on 6 January 2000: whole numbers are new moons and halves are full moons.
static time_t moonTime(double k, bool full) {
    const double RAD = M_PI / 180.0;
    double T = k / 1236.85;
    double E = 1 - 0.002516 * T;
    double S = (2.5534 + 29.10535670 * k) * RAD;                         // the sun's anomaly
    double L = (201.5643 + 385.81693528 * k + 0.0107582 * T * T) * RAD;  // the moon's anomaly
    double F = (160.7108 + 390.67050284 * k - 0.0016118 * T * T) * RAD;  // the moon's latitude
    double node = (124.7746 - 1.56375588 * k) * RAD;
    double jde = FIRST_NEW_MOON + LUNAR_MONTH * k + 0.00015437 * T * T;
    if (full) {
        jde += -0.40614 * sin(L) + 0.17302 * E * sin(S) + 0.01614 * sin(2 * L) + 0.01043 * sin(2 * F)
            + 0.00734 * E * sin(L - S) - 0.00515 * E * sin(L + S) + 0.00209 * E * E * sin(2 * S);
    } else {
        jde += -0.40720 * sin(L) + 0.17241 * E * sin(S) + 0.01608 * sin(2 * L) + 0.01039 * sin(2 * F)
            + 0.00739 * E * sin(L - S) - 0.00514 * E * sin(L + S) + 0.00208 * E * E * sin(2 * S);
    }
    jde += -0.00111 * sin(L - 2 * F) - 0.00057 * sin(L + 2 * F) + 0.00056 * E * sin(2 * L + S)
        - 0.00042 * sin(3 * L) + 0.00042 * E * sin(S + 2 * F) + 0.00038 * E * sin(S - 2 * F)
        - 0.00024 * E * sin(2 * L - S) - 0.00017 * sin(node);
    return (time_t)floor((jde - JULIAN_1970) * 86400.0 - 70.0 + 0.5);    // 70 s: astronomers' time to UTC
}

time_t newMoonTime(long number) { return moonTime(number, false); }
time_t fullMoonTime(long number) { return moonTime(number + 0.5, true); }

float calculateMoonPhase(time_t now) {
    // the average month gives the last new or full moon to within one; then put it right
    double months = (now / 86400.0 + JULIAN_1970 - FIRST_NEW_MOON) / LUNAR_MONTH;
    long number = (long)floor(months);
    bool full = months - number >= 0.5;                                  // which one came last
    auto next = [&] { if (full) number++; full = !full; };
    auto back = [&] { if (!full) number--; full = !full; };
    auto when = [&] { return full ? fullMoonTime(number) : newMoonTime(number); };

    time_t last = when();
    while (last > now) { back(); last = when(); }
    bool sinceFull = full;
    next();
    time_t following = when();
    while (following <= now) { last = following; sinceFull = full; next(); following = when(); }

    float half = 0.5f * (float)((double)(now - last) / (double)(following - last));
    float phase = (sinceFull ? 0.5f : 0.0f) + half;
    return phase < 1.0f ? phase : 0.0f;                                  // rounding just before a new moon
}

bool isFullMoonNight(time_t now, int tzOffsetMinutes) {
    const long long DAY = 86400, HALF = 43200;
    long long local = (long long)now + tzOffsetMinutes * 60LL;
    long long noon = local - ((local - HALF) % DAY + DAY) % DAY;         // the last local noon
    long long start = noon - tzOffsetMinutes * 60LL;
    // the average month gives the number to within one; try those around it
    long guess = (long)floor((start / 86400.0 + JULIAN_1970 - FIRST_NEW_MOON) / LUNAR_MONTH);
    for (long n = guess - 1; n <= guess + 1; n++) {
        long long full = (long long)fullMoonTime(n);
        if (full >= start && full < start + DAY) return true;
    }
    return false;
}

// Low precision sun and moon positions
float getLiveMoonAngle(float latitude, float longitude, time_t now) {
    const double RAD = M_PI / 180.0;
    double d = now / 86400.0 - 10957.5;  // days since 1 Jan 2000, 12:00 UTC
    double tilt = (23.439 - 0.0000004 * d) * RAD;

    // Sun
    double g = (357.528 + 0.9856003 * d) * RAD;
    double sunLon = (280.460 + 0.9856474 * d + 1.915 * sin(g) + 0.020 * sin(2 * g)) * RAD;
    double sunRa = atan2(cos(tilt) * sin(sunLon), cos(sunLon));
    double sunDec = asin(sin(tilt) * sin(sunLon));

    // Moon
    double lon = (218.316 + 13.176396 * d + 6.289 * sin((134.963 + 13.064993 * d) * RAD)) * RAD;
    double lat = 5.128 * sin((93.272 + 13.229350 * d) * RAD) * RAD;
    double ra = atan2(sin(lon) * cos(tilt) - tan(lat) * sin(tilt), cos(lon));
    double dec = asin(sin(lat) * cos(tilt) + cos(lat) * sin(tilt) * sin(lon));

    // Direction of the lit side from celestial north
    double limb = atan2(cos(sunDec) * sin(sunRa - ra),
                        sin(sunDec) * cos(dec) - cos(sunDec) * sin(dec) * cos(sunRa - ra));
    // Tilt of the moon as seen from this location right now
    double hourAngle = fmod(280.46061837 + 360.98564736629 * d + longitude, 360.0) * RAD - ra;
    double tiltAngle = atan2(sin(hourAngle),
                             tan(latitude * RAD) * cos(dec) - sin(dec) * cos(hourAngle));

    double angle = fmod((tiltAngle - limb) / RAD + 720.0, 360.0);
    return (float)angle;
}

Twilight civilTwilight(float latitude, float longitude, int dayOfYear, int offsetMinutes,
                       int &dawn, int &dusk) {
    const double RAD = M_PI / 180.0;
    double g = 2.0 * M_PI * dayOfYear / 365.0;
    double eqTime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g)
                    - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g));
    double decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g)
                  - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
                  - 0.002697 * cos(3 * g) + 0.00148 * sin(3 * g);
    double lat = latitude * RAD;
    double cosH = cos(96.0 * RAD) / (cos(lat) * cos(decl)) - tan(lat) * tan(decl);

    if (cosH < -1.0) { dawn = 0; dusk = 1440; return TWILIGHT_NEVER_DARK; }
    if (cosH > 1.0) { dawn = 0; dusk = 0; return TWILIGHT_NEVER_LIGHT; }

    double h = acos(cosH) / RAD;
    int rawDawn = (int)round(720 - 4 * (longitude + h) - eqTime) + offsetMinutes;
    int rawDusk = (int)round(720 - 4 * (longitude - h) - eqTime) + offsetMinutes;
    dawn = ((rawDawn % 1440) + 1440) % 1440;
    dusk = ((rawDusk % 1440) + 1440) % 1440;
    return TWILIGHT_NORMAL;
}

float rampedBrightness(int minuteOfDay, int dayStart, int nightStart, float day, float night) {
    const int RAMP = 5;  // minutes either side
    int length = (nightStart - dayStart + 1440) % 1440;
    if (nightStart != dayStart && length != 0) {
        // minutes since the switchover, wrapping across midnight
        int sinceDawn = ((minuteOfDay - dayStart + 720 + 1440) % 1440) - 720;
        int sinceDusk = ((minuteOfDay - nightStart + 720 + 1440) % 1440) - 720;
        float x = -1.0f;  // 0 = night level, 1 = day level
        if (abs(sinceDawn) < RAMP) x = (sinceDawn + RAMP) / (2.0f * RAMP);
        else if (abs(sinceDusk) < RAMP) x = 1.0f - (sinceDusk + RAMP) / (2.0f * RAMP);
        if (x >= 0.0f) {
            // steps look even to the eye when the change is multiplied rather than added
            if (night > 0.0f && day > 0.0f) return night * powf(day / night, x);
            return night + (day - night) * x;
        }
    }
    return inWindow(minuteOfDay, dayStart, nightStart) ? day : night;
}
