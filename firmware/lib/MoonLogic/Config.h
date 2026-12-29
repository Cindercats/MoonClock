#ifndef CONFIG_H
#define CONFIG_H

#include "EffectIds.h"

#define LED_PIN 4
#define NUM_LEDS 255       // the most LEDs a clock can have
#define DEFAULT_LED_COUNT 198  // until LED Count is set on the web page
#define MIN_LED_COUNT 60   // the fewest

// A date to celebrate (month 0 = not used). year 0 means every year; otherwise it is
// the one year (2000 to 2099) in which it is celebrated.
#define MAX_DATES 6
struct SpecialDate {
    int month;
    int day;
    char colour[8];  // "#RRGGBB"
    int year;
};

inline bool specialDateMatches(const SpecialDate &d, int month, int day, int year) {
    return d.month == month && d.day == day && (d.year == 0 || d.year == year);
}

// Everything the user can change. How each setting is saved, limited and
// sent to the web page is described in one table, in Settings.cpp.
struct ConfigSettings {
    // Wi-Fi
    char wifiSsid[64];
    char wifiPassword[64];

    // Time (for testing)
    int testHour;
    int testMinute;
    bool useManualTime;

    // Colours ("#RRGGBB")
    char colorHour[8];
    char colorMinute[8];
    char colorSecond[8];
    char colorMoon[8];

    // Brightness (0.0 to 1.0)
    float brightnessDay;       // the moon. The effects follow these too
    float brightnessNight;
    float brightnessHandsDay;
    float brightnessHandsNight;
    bool useManualHands;       // keep the hands at one level, whatever the time and moon
    float manualHands;
    bool dynamicBrightness;    // the hands dim as the moon shrinks...
    float newMoonLevel;        // ...to this share of their brightness at new moon

    // Moon
    float moonPhase;           // 0.0 = new moon, 0.5 = full moon
    bool useManualMoonPhase;   // false = work it out from the date
    float moonArcAngleOffset;  // degrees clockwise from the top
    bool useManualArcAngle;    // false = follow the live moon

    // Display
    bool displayTime;          // false = hide the clock hands
    bool secondHand;           // show the second hand too
    int hourWidth;             // LEDs: 1, 3 or 5, so that a hand has a middle
    int minuteWidth;
    int secondWidth;
    bool dynamicWidth;         // these are the widths at full moon, and shrink to 1 at new moon
    bool clockEnabled;         // not saved: set from displayTime when drawing
    int ledCount;

    // Location, which sets the time zone, dawn and dusk
    float latitude;
    float longitude;
    int tzOffsetMinutes;       // minutes east of UTC, looked up from the location

    // Day and night
    bool useManualDayNight;
    int dayStartMinutes;       // minutes after midnight
    int nightStartMinutes;

    // Effects
    int effectFlags;           // EFFECT_* bits
    int chimeFromHour;
    int chimeToHour;
    SpecialDate specialDates[MAX_DATES];
    int rainThreshold;         // % chance of rain that starts the ripple
    int rainEveryMinutes;
    int rainSeconds;
    float rainBrightness;      // 0.5 is the brightness it was designed with, and 1.0 twice that
    int snowThreshold;         // % chance of snow that starts the snow show
    float snowBrightness;      // on the same scale as the rain

    // Operating hours
    bool operatingEnabled;
    int onMinutes;
    int offMinutes;
};

#endif
