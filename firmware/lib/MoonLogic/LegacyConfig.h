#ifndef LEGACY_CONFIG_H
#define LEGACY_CONFIG_H

// The layout that earlier versions saved as one block of bytes. It is kept ONLY
// so that settings saved by those versions can be read once and moved to the new
// storage. Never change it.

struct LegacySpecialDate {
    int month;
    int day;
    char colour[8];
};

struct LegacyConfig {
    // WiFi
    char wifiSsid[64];
    char wifiPassword[64];

    // Time
    int testHour;
    int testMinute;
    bool useManualTime;

    // Colors (hex strings)
    char colorHour[8];      // e.g. "#FF0000"
    char colorMinute[8];    // e.g. "#00FF00"
    char colorMoon[8];      // e.g. "#FFFFFF"

    // Brightness
    float brightnessDay;
    float brightnessNight;

    // Moon Phase
    float moonPhaseOffset;  // degrees
    float moonPhase;        // 0.0-1.0 (0.0 = New Moon, 0.5 = Full Moon) - manual/test setting
    bool useManualMoonPhase; // when false, moonPhase is computed live

    // Display
    bool displayTime;       // false = do not display clock hands (Time off)
    bool clockEnabled;      // show clock hands

    // Ring alignment / strip
    int ringOffset;         // physical rotation of ring, in LEDs
    char colorOrder[8];     // strip byte order: "rgb","grb","brg","bgr","rbg","gbr"

    // Location for sunrise/sunset
    float latitude;
    float longitude;
    float timezoneOffset;

    // Timer schedule
    bool timerScheduleEnabled;
    int timerOffHour;
    int timerOnHour;

    // Moon arc
    float moonArcAngleOffset;
    bool moonArcRotationEnabled;
    char moonArcRotationDirection[4];
    float moonArcRotationPeriod;

    // LED count
    int ledCount;

    // CHANGED: day/night switching. New fields must stay at the end so that
    // previously saved settings can still be read
    bool useManualDayNight;  // false = use civil dawn and dusk
    int dayStartMinutes;     // manual times, in minutes after midnight
    int nightStartMinutes;

    // CHANGED: false = arc follows the live moon, true = use moonArcAngleOffset
    bool useManualArcAngle;

    // CHANGED: which effects are switched on, one bit each (see Effects.h)
    int effectFlags;

    // CHANGED: the chime only sounds between these hours (inclusive, 0-23)
    int chimeFromHour;
    int chimeToHour;

    // CHANGED: your own special dates
    LegacySpecialDate specialDates[6];

    // CHANGED: rain ripple settings
    int rainThreshold;      // % chance of rain that triggers it
    int rainEveryMinutes;   // how often it plays
    int rainSeconds;        // how long it lasts

    // CHANGED: operating hours (ints, to keep saved settings compatible)
    int operatingEnabled;   // 1 = only on between onMinutes and offMinutes
    int onMinutes;          // minutes after midnight
    int offMinutes;

    // CHANGED: the local time zone for the chosen location, in minutes east of UTC.
    // It is looked up from the internet and kept here for when there is no connection
    int tzOffsetMinutes;
};

#endif
