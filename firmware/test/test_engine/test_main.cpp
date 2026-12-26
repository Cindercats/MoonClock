// Your original three engine checks, moved to the new settings and to the same
// test style as the other two folders (Unity).
// Delete the old file firmware/test/test_engine/test_engine.cpp: this one replaces it.
#include <unity.h>
#include <stdio.h>
#include "Engine.h"
#include "Settings.h"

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

int main(int, char **) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    UNITY_BEGIN();
    RUN_TEST(test_hexToRgb);
    RUN_TEST(test_hexToRgb_badInputIsBlack);
    RUN_TEST(test_mapTimeToLEDIndices);
    RUN_TEST(test_calculateCurrentBrightness_dayAndNight);
    RUN_TEST(test_calculateCurrentBrightness_rampsBetweenNightAndDay);
    RUN_TEST(test_generateLEDStripBuffer_drawsHandsAndMoon);
    return UNITY_END();
}
