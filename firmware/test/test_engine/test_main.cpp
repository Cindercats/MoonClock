// Your original three engine checks, moved to the new settings and to the same
// test style as the other two folders (Unity).
// Delete the old file firmware/test/test_engine/test_engine.cpp: this one replaces it.
#include <unity.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "Engine.h"
#include "Settings.h"
#include <algorithm>

using std::max;
using std::min;

void setUp(void) {}
void tearDown(void) {}

void test_hexToRgb() {
    RGBColor r = hexToRgb("#FF0000");
    TEST_ASSERT_TRUE(r.r == 255 && r.g == 0 && r.b == 0);
    RGBColor g = hexToRgb("#00FF00");
    TEST_ASSERT_TRUE(g.r == 0 && g.g == 255 && g.b == 0);
}

void test_hexToRgb_badInputIsBlack() {
    RGBColor c = hexToRgb(nullptr);
    TEST_ASSERT_TRUE(c.r == 0 && c.g == 0 && c.b == 0);
    c = hexToRgb("FF0000");  // no #
    TEST_ASSERT_TRUE(c.r == 0 && c.g == 0 && c.b == 0);
}

void test_mapTimeToLEDIndices() {
    int h_idx, m_idx;
    // 12:00: both hands at the top
    mapTimeToLEDIndices(12, 0, 190, h_idx, m_idx);
    TEST_ASSERT_EQUAL_INT(95, h_idx);
    TEST_ASSERT_EQUAL_INT(95, m_idx);
    // 06:00: hour hand at LED 0 (the bottom), minute hand still at the top
    mapTimeToLEDIndices(6, 0, 190, h_idx, m_idx);
    TEST_ASSERT_EQUAL_INT(0, h_idx);
    TEST_ASSERT_EQUAL_INT(95, m_idx);
}

static ConfigSettings fixedDayNight() {
    ConfigSettings c;
    setDefaultSettings(c);
    c.ledCount = 190;
    c.brightnessDay = 1.0f;
    c.brightnessNight = 0.1f;
    c.useManualDayNight = true;  // day 06:00 to 18:00, so the test does not depend on today's date
    c.dayStartMinutes = 6 * 60;
    c.nightStartMinutes = 18 * 60;
    return c;
}

void test_calculateCurrentBrightness_dayAndNight() {
    ConfigSettings conf = fixedDayNight();
    TEST_ASSERT_EQUAL_FLOAT(1.0f, calculateCurrentBrightness(12, 0, conf));   // noon
    TEST_ASSERT_EQUAL_FLOAT(0.1f, calculateCurrentBrightness(3, 0, conf));    // 3 AM
    TEST_ASSERT_EQUAL_FLOAT(0.1f, calculateCurrentBrightness(23, 30, conf));  // late evening
}

void test_calculateCurrentBrightness_rampsBetweenNightAndDay() {
    ConfigSettings conf = fixedDayNight();
    float atDawn = calculateCurrentBrightness(6, 0, conf);
    TEST_ASSERT_TRUE(atDawn > 0.1f && atDawn < 1.0f);
    float before = calculateCurrentBrightness(5, 57, conf);
    float after = calculateCurrentBrightness(6, 3, conf);
    TEST_ASSERT_TRUE(before < atDawn && atDawn < after);
}

void test_generateLEDStripBuffer_drawsHandsAndMoon() {
    ConfigSettings conf = fixedDayNight();
    conf.useManualArcAngle = true;
    conf.moonArcAngleOffset = 0;
    static RGBColor buf[NUM_LEDS];
    generateLEDStripBuffer(12, 0, 0.5f, buf, conf.ledCount, conf);
    int lit = 0;
    for (int i = 0; i < conf.ledCount; i++) if (buf[i].r || buf[i].g || buf[i].b) lit++;
    TEST_ASSERT_TRUE(lit > 0);
    // the new moon (phase 0) draws no arc, so only the hands remain
    generateLEDStripBuffer(12, 0, 0.0f, buf, conf.ledCount, conf);
    int handsOnly = 0;
    for (int i = 0; i < conf.ledCount; i++) if (buf[i].r || buf[i].g || buf[i].b) handsOnly++;
    TEST_ASSERT_TRUE(handsOnly > 0 && handsOnly < lit);
}

void test_handsHaveTheirOwnBrightness() {
    ConfigSettings conf = fixedDayNight();
    conf.brightnessHandsDay = 0.4f;
    conf.brightnessHandsNight = 0.3f;
    TEST_ASSERT_EQUAL_FLOAT(0.4f, calculateHandBrightness(12, 0, conf));
    TEST_ASSERT_EQUAL_FLOAT(0.3f, calculateHandBrightness(3, 0, conf));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, calculateCurrentBrightness(12, 0, conf));  // the moon is not affected
    TEST_ASSERT_EQUAL_FLOAT(0.1f, calculateCurrentBrightness(3, 0, conf));

    // a full moon lights every LED; the hands are red and green, at 12:00 on the top LED (95)
    static RGBColor buf[NUM_LEDS];
    generateLEDStripBuffer(3, 0, 0.5f, buf, conf.ledCount, conf, 0.5f, 1.0f);
    TEST_ASSERT_EQUAL_INT(255, buf[95].g);
    TEST_ASSERT_EQUAL_INT(63, buf[20].r);   // half of the moon's usual 127
    generateLEDStripBuffer(3, 0, 0.5f, buf, conf.ledCount, conf, 1.0f, 0.5f);
    TEST_ASSERT_EQUAL_INT(127, buf[95].g);
    TEST_ASSERT_EQUAL_INT(127, buf[20].r);
    generateLEDStripBuffer(3, 0, 0.5f, buf, conf.ledCount, conf, 0.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(0, buf[20].r);    // hands only
    TEST_ASSERT_EQUAL_INT(255, buf[95].g);
}

void test_secondHand_goesOnceRoundEveryRing() {
    for (int count = MIN_LED_COUNT; count <= NUM_LEDS; count++) {
        TEST_ASSERT_EQUAL_INT(count / 2, secondHandLED(0, count));  // starts at the top
        int last = secondHandLED(0, count), moves = 0;
        for (int ms = 1; ms < 60000; ms += 7) {
            int led = secondHandLED(ms / 1000.0f, count);
            TEST_ASSERT_TRUE(led >= 0 && led < count);
            if (led == last) continue;
            TEST_ASSERT_EQUAL_INT((last + 1) % count, led);         // one LED at a time, clockwise
            last = led;
            moves++;
        }
        TEST_ASSERT_EQUAL_INT(count - 1, moves);
        // never far from the minute hand's scale: 15 seconds is where 15 minutes is
        int hour, minute;
        mapTimeToLEDIndices(12, 15, count, hour, minute);
        TEST_ASSERT_TRUE(abs(secondHandLED(15, count) - minute) <= 1);
    }
}

// How many LEDs are red (hour) and green (minute) with no moon
static void countHands(const ConfigSettings &c, int hour, int minute, int &red, int &green) {
    static RGBColor buf[NUM_LEDS];
    generateLEDStripBuffer(hour, minute, 0.0f, buf, c.ledCount, c);
    red = green = 0;
    for (int i = 0; i < c.ledCount; i++) { red += buf[i].r == 255; green += buf[i].g == 255; }
}

void test_handWidths_everyCombination() {
    ConfigSettings c = fixedDayNight();
    // even sizes only: on an odd ring the hands are one LED apart at 12:00, so neither hides the other
    for (int count = MIN_LED_COUNT; count <= NUM_LEDS; count += 14) {
        c.ledCount = count;
        for (c.hourWidth = 1; c.hourWidth <= 5; c.hourWidth += 2) {
            for (c.minuteWidth = 1; c.minuteWidth <= 5; c.minuteWidth += 2) {
                int red, green;
                countHands(c, 3, 0, red, green);   // apart: each has its own width
                TEST_ASSERT_EQUAL_INT(c.hourWidth, red);
                TEST_ASSERT_EQUAL_INT(c.minuteWidth, green);

                countHands(c, 12, 0, red, green);  // together: the narrower is whole, the wider shows round it
                if (c.hourWidth == c.minuteWidth) {
                    TEST_ASSERT_EQUAL_INT(2, red);
                    TEST_ASSERT_EQUAL_INT(c.minuteWidth, green);
                } else {
                    int narrow = min(c.hourWidth, c.minuteWidth), wide = max(c.hourWidth, c.minuteWidth);
                    TEST_ASSERT_EQUAL_INT(narrow, c.hourWidth < c.minuteWidth ? red : green);
                    TEST_ASSERT_EQUAL_INT(wide - narrow, c.hourWidth < c.minuteWidth ? green : red);
                }
            }
        }
    }
}

void test_secondHand_goesUnderNarrowerHands() {
    ConfigSettings c = fixedDayNight();        // 190 LEDs
    c.hourWidth = 5;
    c.minuteWidth = 1;
    Hands h = placeHands(3, 0, c.ledCount, c);  // the minute hand is on LED 95
    TEST_ASSERT_EQUAL_FLOAT(0, secondHandShows(h, 95, c.ledCount, 1));
    TEST_ASSERT_EQUAL_FLOAT(1, secondHandShows(h, 96, c.ledCount, 1));
    TEST_ASSERT_EQUAL_FLOAT(1, secondHandShows(h, 95, c.ledCount, 0));         // as narrow: on top
    TEST_ASSERT_EQUAL_FLOAT(1, secondHandShows(h, h.hourLED, c.ledCount, 1));  // the wide hour hand is beneath
}

void test_dynamicWidth_shrinksGraduallyWithTheMoon() {
    ConfigSettings c = fixedDayNight();        // 190 LEDs
    c.hourWidth = c.minuteWidth = 5;
    c.dynamicWidth = true;
    c.useManualArcAngle = true;
    c.moonArcAngleOffset = 270;                // the moon stays away from the minute hand at 3:00
    strcpy(c.colorMoon, "#000000");            // and does not add any light
    static RGBColor buf[NUM_LEDS];
    int last = 0;
    for (int step = 0; step <= 100; step++) {  // new moon to full moon
        generateLEDStripBuffer(3, 0, step / 200.0f, buf, c.ledCount, c);
        TEST_ASSERT_EQUAL_INT(255, buf[95].g);                              // the middle is always solid
        int light = 0;
        for (int d = 0; d <= 3; d++) {
            TEST_ASSERT_EQUAL_INT(buf[95 - d].g, buf[95 + d].g);            // the same each side
            light += buf[95 + d].g;
        }
        if (step > 0) TEST_ASSERT_TRUE(light >= last && light - last <= 12);  // never jumps
        last = light;
        if (step == 0) TEST_ASSERT_EQUAL_INT(255, light);                   // 1 LED
        if (step == 50) TEST_ASSERT_EQUAL_INT(2 * 255, light);              // 3 LEDs
        if (step == 100) TEST_ASSERT_EQUAL_INT(3 * 255, light);             // 5 LEDs
    }
    // at new moon the hand beneath still shows when they meet
    int red, green;
    countHands(c, 12, 0, red, green);
    TEST_ASSERT_TRUE(red == 2 && green == 1);
    c.hourWidth = 1;                           // now the hour hand is meant to be on top
    Hands h = placeHands(12, 0, c.ledCount, c, 0.1f);
    TEST_ASSERT_TRUE(h.hourSide == 0 && h.minuteSide == 1);
    c.dynamicWidth = false;
    TEST_ASSERT_EQUAL_FLOAT(1, handWidthScale(c, 0));
}

void test_dynamicBrightness_followsTheMoon() {
    ConfigSettings c = fixedDayNight();
    TEST_ASSERT_EQUAL_FLOAT(1, handBrightnessScale(c, 0));  // off to begin with
    c.dynamicBrightness = true;
    c.newMoonLevel = 0.3f;
    TEST_ASSERT_EQUAL_FLOAT(0.3f, handBrightnessScale(c, 0));
    TEST_ASSERT_EQUAL_FLOAT(0.65f, handBrightnessScale(c, 0.25f));
    TEST_ASSERT_EQUAL_FLOAT(1, handBrightnessScale(c, 0.5f));
    TEST_ASSERT_EQUAL_FLOAT(0.65f, handBrightnessScale(c, 0.75f));
}

void test_manualHandBrightness_ignoresTheTimeAndMoon() {
    ConfigSettings c = fixedDayNight();
    c.brightnessHandsDay = 1.0f;
    c.brightnessHandsNight = 0.0f;
    c.dynamicBrightness = true;
    c.manualHands = 0.6f;
    c.useManualHands = true;
    for (int hour = 0; hour < 24; hour++) TEST_ASSERT_EQUAL_FLOAT(0.6f, calculateHandBrightness(hour, 0, c));
    for (float phase = 0; phase < 1; phase += 0.1f) TEST_ASSERT_EQUAL_FLOAT(1, handBrightnessScale(c, phase));
    TEST_ASSERT_EQUAL_FLOAT(0.1f, calculateCurrentBrightness(3, 0, c));  // the moon is not affected
    c.useManualHands = false;
    TEST_ASSERT_EQUAL_FLOAT(0.0f, calculateHandBrightness(3, 0, c));
}

int main(int, char **) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    UNITY_BEGIN();
    RUN_TEST(test_hexToRgb);
    RUN_TEST(test_hexToRgb_badInputIsBlack);
    RUN_TEST(test_mapTimeToLEDIndices);
    RUN_TEST(test_calculateCurrentBrightness_dayAndNight);
    RUN_TEST(test_calculateCurrentBrightness_rampsBetweenNightAndDay);
    RUN_TEST(test_generateLEDStripBuffer_drawsHandsAndMoon);
    RUN_TEST(test_handsHaveTheirOwnBrightness);
    RUN_TEST(test_secondHand_goesOnceRoundEveryRing);
    RUN_TEST(test_handWidths_everyCombination);
    RUN_TEST(test_secondHand_goesUnderNarrowerHands);
    RUN_TEST(test_dynamicWidth_shrinksGraduallyWithTheMoon);
    RUN_TEST(test_dynamicBrightness_followsTheMoon);
    RUN_TEST(test_manualHandBrightness_ignoresTheTimeAndMoon);
    return UNITY_END();
}
