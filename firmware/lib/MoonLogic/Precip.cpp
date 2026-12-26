#include "Precip.h"

static bool isSnowCode(int code) {
    return (code >= 71 && code <= 77) || code == 85 || code == 86;  // WMO: snow fall, snow grains, snow showers
}

int highestSnowChance(const int *chance, const float *snowfallCm, const int *weatherCode, int hours) {
    int highest = 0;
    for (int i = 0; i < hours; i++) {
        if (snowfallCm[i] > 0.0f || isSnowCode(weatherCode[i])) {
            if (chance[i] > highest) highest = chance[i];
        }
    }
    return highest;
}
