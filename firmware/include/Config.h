#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#define LED_PIN             4
#define LED_COLOR_ORDER     RGB
#define LED_CHIPSET         WS2812B
#define DEFAULT_LED_COUNT   196

struct ConfigSettings {
    int ledCount;
    char colorHour[8];
    char colorMinute[8];
    char colorMoonArc[8];
    float brightnessDay;
    float brightnessNight;
    char dimmingMode[16];
    bool clockEnabled;
    char wifiSsid[64];
    char wifiPassword[64];
    bool timerScheduleEnabled;
    int timerOffHour;
    int timerOnHour;
    int testHour;
    int testMinute;
    bool useManualTime;
    float moonArcAngleOffset;
    bool moonArcRotationEnabled;
    char moonArcRotationDirection[4];
    float moonArcRotationPeriod;
    float latitude;
    float longitude;
    float timeZoneOffset;
};

#endif
