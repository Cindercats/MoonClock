#ifndef CLOCK_PARTS_H
#define CLOCK_PARTS_H

// What the parts of the clock program share. The parts are:
//   main.cpp         start-up and the main loop
//   ClockRender.cpp  works out the clock picture and fades between pictures
//   Power.cpp        operating hours and the on/off button
//   Timezone.cpp     keeps the local time right for the chosen place
//   StatusLight.cpp  start-up light show, Wi-Fi status and the IP number

#include <Arduino.h>
#include <FastLED.h>
#include "Config.h"
#include "Engine.h"

#define BRIGHTNESS 128                 // raised from 64 so the hands are brighter (the moon is scaled in Engine.cpp)
#define IP_DISPLAY_MS 5000             // how long the IP number stays on screen

// The picture, and the settings (defined in main.cpp)
extern CRGB leds[NUM_LEDS];
extern CRGB clockFrame[NUM_LEDS];      // the clock without any effects
extern ConfigSettings config;           // only main.cpp changes it. Everyone else goes through the Inbox
extern RGBColor ledBuffer[NUM_LEDS];

// main.cpp
extern bool shouldRedraw;              // redraw the clock straight away

// Power.cpp
extern bool clockPower;                // the ring is dark when off, but Wi-Fi and the web page keep running
void requestPower(bool on);            // the web page's button
void updatePower(unsigned long now);

// Timezone.cpp
void updateTimezone();

// ClockRender.cpp
CRGB remapColorWW(uint8_t r, uint8_t g, uint8_t b);  // swaps channels to suit the strip's colour order
bool startClockChange(unsigned long now);   // to the current time. False if it is needed and not known yet
void updateClock(unsigned long now);   // moves the hands, if they are due to move
void clearClock();                     // forgets the picture, so the clock fades in next time

// StatusLight.cpp
void snakeTest();
void updateStatusLight();
bool clockMayDraw();                   // false while waiting for the first connection or showing the IP number
void clockWasDrawn();                  // the time is known, so the clock no longer needs Wi-Fi

#endif
