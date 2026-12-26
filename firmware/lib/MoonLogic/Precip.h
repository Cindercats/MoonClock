#ifndef PRECIP_H
#define PRECIP_H

// Reads the hourly forecast for snow (no Arduino code, so it can be tested).

// The highest chance of precipitation, in %, among the hours that are forecast to bring
// snow: any hour with snowfall above zero, or a snow weather code (71 to 77, 85, 86).
// Returns 0 when no hour has snow, so a real forecast with no snow is not "unknown".
int highestSnowChance(const int *chance, const float *snowfallCm, const int *weatherCode, int hours);

#endif
