#ifndef ASTRO_H
#define ASTRO_H

#include <time.h>

// Moon, sun and day/night maths. No Arduino code in here, so it can be tested on
// a computer.

// How far through the lunar month: 0 = new moon, 0.5 = full moon. It runs evenly between
// the real new and full moons, which are not evenly spaced.
float calculateMoonPhase(time_t now);

// The exact moment (UTC) of a new or full moon, to within a few minutes. Number 0 is the new
// moon on 6 January 2000 and number 0 is the full moon on 21 January 2000.
time_t newMoonTime(long number);
time_t fullMoonTime(long number);

// True if a full moon falls between the noon before and the noon after this night. So a
// full moon belongs to one night only: the one nearest to it. tzOffsetMinutes is the
// local time zone, minutes east of UTC.
bool isFullMoonNight(time_t now, int tzOffsetMinutes);

// Direction of the moon's lit side as seen from a place, in degrees clockwise
// from the top
float getLiveMoonAngle(float latitude, float longitude, time_t now);

enum Twilight {
    TWILIGHT_NORMAL,      // dawn and dusk both happen
    TWILIGHT_NEVER_DARK,  // it stays light all day
    TWILIGHT_NEVER_LIGHT  // it stays dark all day
};

// Civil dawn and dusk (the sun 6 degrees below the horizon) as minutes after
// midnight local time. dayOfYear counts from 0 on 1 January.
// offsetMinutes is the local time zone's offset from UTC.
Twilight civilTwilight(float latitude, float longitude, int dayOfYear, int offsetMinutes,
                       int &dawn, int &dusk);

// The brightness for a minute of the day. It changes gradually over the 10
// minutes around dayStart and nightStart (5 either side) instead of jumping.
float rampedBrightness(int minuteOfDay, int dayStart, int nightStart, float day, float night);

#endif
