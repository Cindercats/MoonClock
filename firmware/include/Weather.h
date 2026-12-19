#ifndef WEATHER_H
#define WEATHER_H

#include "Config.h"

void startWeather(const ConfigSettings &config);  // safe to call repeatedly
// CHANGED: the location's current UTC offset in minutes (daylight saving included).
// Returns false until the first successful lookup
bool weatherTimezone(int &minutes);
int rainChance();  // highest % chance of rain in the next 3 hours, -1 if unknown

#endif
