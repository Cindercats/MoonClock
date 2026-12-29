#ifndef RING_H
#define RING_H

#include <stdlib.h>
#include "Config.h"

// Working out positions and lengths on a ring of any size. No Arduino code, so it can be tested.

// The effects were designed on a ring of this many LEDs
#define DESIGN_LEDS 198

// The number of LEDs to use, always within the size of the arrays
inline int ringSize(const ConfigSettings &config) {
    int n = config.ledCount;
    return n < MIN_LED_COUNT ? MIN_LED_COUNT : n > NUM_LEDS ? NUM_LEDS : n;
}

// How much bigger or smaller this ring is than the one the effects were designed on
inline float ringScale(int count) { return count / (float)DESIGN_LEDS; }

// A length chosen on the design ring, as the same share of this one. Never less than 1.
inline int ringLength(int designLength, int count) {
    int length = (designLength * count + DESIGN_LEDS / 2) / DESIGN_LEDS;
    return length < 1 ? 1 : length;
}

// Brings any position, however far past either end, back onto the ring
inline int ringIndex(int position, int count) {
    int i = position % count;
    return i < 0 ? i + count : i;
}

// Number of LEDs between two positions on a ring
inline int circularDistance(int a, int b, int count) {
    int d = abs(a - b);
    return d < count - d ? d : count - d;
}

// True if LED i is one of the LEDs the clock hands cover. Each hand covers its "side" either
// side of its centre, and the hour hand one more, as it can widen when it meets the minute
// hand. A negative hand position means that hand is not drawn.
inline bool nearHand(int i, int count, int hourLED, int minuteLED, int hourSide = 1, int minuteSide = 1) {
    return hourLED >= 0 && (circularDistance(i, hourLED, count) <= hourSide + 1 ||
                            circularDistance(i, minuteLED, count) <= minuteSide);
}

#endif
