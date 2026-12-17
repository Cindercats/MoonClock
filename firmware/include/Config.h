#ifndef CONFIG_H
#define CONFIG_H

#define LED_PIN 4
#define NUM_LEDS 198
#define DEFAULT_LED_COUNT 198

struct ConfigSettings {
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
};

#endif