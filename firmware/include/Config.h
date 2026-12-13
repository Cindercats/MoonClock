#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ========================================== 
// 1. Hardware & Board Pin Configuration
// ==========================================
// Pin assignments may vary depending on the chosen ESP32 board. 
// Adjust these defaults as necessary for your final development board.

#define LED_PIN             8        // Recommended GPIO 8 for ESP32-C3 Supermini
#define LED_COLOR_ORDER     GRB      // Strip Color Ordering
#define LED_CHIPSET         WS2812B  // Strip Chipset Type

// ==========================================
// 2. Default Clock Configuration & Variable Limits
// ==========================================
#define DEFAULT_LED_COUNT   190      // Approximate or planned physical LED count

// ==========================================
// 3. Central Configuration Data Structure
// ==========================================
struct ConfigSettings {
    int ledCount;                    // Dynamic LED Count (x)
    char colorHour[8];               // Hex code (e.g., "#FF0000")
    char colorMinute[8];             // Hex code (e.g., "#00FF00")
    char colorMoonArc[8];            // Hex code (e.g., "#FFFFFF")
    float brightnessDay;             // Maximum daylight brightness (0.0 - 1.0)
    float brightnessNight;           // Minimum nocturnal brightness (0.0 - 1.0)
    char dimmingMode[16];            // "manual" or "internet"
    bool clockEnabled;               // Toggle rendering of clock hands

    // WiFi settings
    char wifiSsid[64];
    char wifiPassword[64];

    // Timer Schedule Settings
    bool timerScheduleEnabled;
    int timerOffHour;                // Hour to turn lights off (0-23)
    int timerOnHour;                 // Hour to turn lights on (0-23)

    // Moon Arc settings
    float moonArcAngleOffset;        // 0-360 degrees center angle
    bool moonArcRotationEnabled;
    char moonArcRotationDirection[4]; // "cw" or "ccw"
    float moonArcRotationPeriod;     // Hours for full rotation

    // Localization
    float latitude;                  // London default: 51.5074
    float longitude;                 // London default: -0.1278
    float timeZoneOffset;            // Hours from UTC
};

#endif // CONFIG_H