#include <unity.h>
#include <stdio.h>
#include "Astro.h"
#include "TimeUtil.h"
#include "Ring.h"
#include "Schedule.h"
#include "Engine.h"
#include "Settings.h"
#include "Precip.h"
#include "Pagan.h"
#include "WifiStatus.h"
#include <stdlib.h>

void setUp(void) {}
void tearDown(void) {}

// --- what the ring shows as Wi-Fi comes and goes ----------------------------

// connected at 1 s with the IP number 147, number gone after 5 s, then the clock drawn
static WifiStatus runningClock() {
    WifiStatus s;
    s.update(true, 147, 1000, 5000);
    s.update(true, 147, 7000, 5000);
    s.clockDrawn = true;
    return s;
}

void test_wifi_startUp() {
    WifiStatus s;
    TEST_ASSERT_EQUAL_INT(VIEW_WAITING, s.update(false, -1, 0, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_NUMBER, s.update(true, 147, 1000, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_NUMBER, s.update(true, 147, 6000, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_CLOCK, s.update(true, 147, 6001, 5000));
    // lost before the time was known: wait again, then show the number again
    TEST_ASSERT_EQUAL_INT(VIEW_WAITING, s.update(false, -1, 7000, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_NUMBER, s.update(true, 147, 8000, 5000));
}

void test_wifi_dropoutKeepsTheClockRunning() {
    WifiStatus s = runningClock();
    TEST_ASSERT_EQUAL_INT(VIEW_CLOCK, s.update(false, -1, 8000, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_CLOCK, s.update(false, -1, 90000000, 5000));  // a day later
    TEST_ASSERT_EQUAL_INT(VIEW_CLOCK, s.update(true, 147, 90001000, 5000));  // back, same address
}

void test_wifi_newAddressIsShown() {
    WifiStatus s = runningClock();
    s.update(false, -1, 8000, 5000);
    TEST_ASSERT_EQUAL_INT(VIEW_NUMBER, s.update(true, 52, 9000, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_NUMBER, s.update(false, -1, 10000, 5000));    // lost again part-way
    TEST_ASSERT_EQUAL_INT(VIEW_CLOCK, s.update(false, -1, 14001, 5000));
    TEST_ASSERT_EQUAL_INT(VIEW_CLOCK, s.update(true, 52, 15000, 5000));
}

// --- ring positions and "has it already played?" ----------------------------

void test_ringIndex_isAlwaysOnTheRing() {
    TEST_ASSERT_EQUAL_INT(0, ringIndex(0, 198));
    TEST_ASSERT_EQUAL_INT(197, ringIndex(-1, 198));
    TEST_ASSERT_EQUAL_INT(0, ringIndex(198, 198));
    for (int count = 1; count <= NUM_LEDS; count++) {
        for (int position = -400; position <= 400; position++) {
            int i = ringIndex(position, count);
            TEST_ASSERT_TRUE(i >= 0 && i < count && (position - i) % count == 0);
        }
    }
}

void test_minuteStamp_differsEachMinuteAndDay() {
    struct tm a = {};
    a.tm_year = 126; a.tm_yday = 364; a.tm_hour = 8; a.tm_min = 5;
    struct tm later = a, tomorrow = a, newYear = a;
    later.tm_min = 6;
    tomorrow.tm_yday = 365;
    newYear.tm_year = 127; newYear.tm_yday = 0;
    TEST_ASSERT_TRUE(minuteStamp(a) == minuteStamp(a));
    TEST_ASSERT_TRUE(minuteStamp(later) == minuteStamp(a) + 1);
    TEST_ASSERT_TRUE(minuteStamp(tomorrow) != minuteStamp(a));
    TEST_ASSERT_TRUE(minuteStamp(newYear) > minuteStamp(tomorrow));
}

// --- the full moon night ---------------------------------------------------

static time_t utc(int y, int m, int d, int hh, int mm) {
    y -= m <= 2;
    long era = y / 400, yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    return (time_t)days * 86400 + hh * 3600 + mm * 60;
}

void test_fullMoonTime_agreesWithTheTable() {
    // blue moons and supermoons in the pagan table are full moons worked out by other software
    int checked = 0;
    for (int i = 0; i < kPaganTableCount; i++) {
        const PaganEvent &e = kPaganTable[i];
        if (e.kind != PAGAN_BLUE && e.kind != PAGAN_SUPER) continue;
        long long expected = utc(e.year, e.month, e.day, e.hour, e.minute), best = 1LL << 40;
        for (long n = 300; n < 600; n++) {
            long long diff = llabs((long long)fullMoonTime(n) - expected);
            if (diff < best) best = diff;
        }
        TEST_ASSERT_TRUE(best <= 5 * 60);
        checked++;
    }
    TEST_ASSERT_TRUE(checked > 20);
}

void test_fullMoonNight_earlyMorning() {
    // full at 01:28 on 24 December 2026 in London: the night of the 23rd only
    TEST_ASSERT_FALSE(isFullMoonNight(utc(2026, 12, 23, 6, 0), 0));
    TEST_ASSERT_TRUE(isFullMoonNight(utc(2026, 12, 23, 17, 0), 0));
    TEST_ASSERT_TRUE(isFullMoonNight(utc(2026, 12, 24, 0, 0), 0));
    TEST_ASSERT_TRUE(isFullMoonNight(utc(2026, 12, 24, 7, 0), 0));
    TEST_ASSERT_FALSE(isFullMoonNight(utc(2026, 12, 24, 17, 0), 0));
}

void test_fullMoonNight_evening() {
    // full at 14:54 UTC on 24 November 2026, which is 20:54 six hours to the east
    TEST_ASSERT_FALSE(isFullMoonNight(utc(2026, 11, 23, 23, 0), 360));  // 05:00 on the 24th
    TEST_ASSERT_TRUE(isFullMoonNight(utc(2026, 11, 24, 12, 0), 360));   // 18:00 on the 24th
    TEST_ASSERT_TRUE(isFullMoonNight(utc(2026, 11, 25, 0, 0), 360));    // 06:00 on the 25th
    TEST_ASSERT_FALSE(isFullMoonNight(utc(2026, 11, 25, 12, 0), 360));
}

void test_fullMoonNight_oneNightEveryMonth() {
    const int zones[3] = { -480, 0, 720 };
    for (int tz : zones) {
        int nights = 0, last = -100;
        for (int day = 0; day < 7305; day++) {  // 20 years of midnights
            if (!isFullMoonNight(utc(2026, 1, 1, 0, 0) + day * 86400LL - tz * 60, tz)) continue;
            if (nights) TEST_ASSERT_TRUE(day - last == 29 || day - last == 30);
            last = day;
            nights++;
        }
        TEST_ASSERT_TRUE(nights == 247 || nights == 248);
    }
}

// --- time helpers ---------------------------------------------------------

void test_inWindow_plain() {
    TEST_ASSERT_TRUE(inWindow(500, 420, 1380));
    TEST_ASSERT_TRUE(inWindow(420, 420, 1380));    // start is included
    TEST_ASSERT_FALSE(inWindow(1380, 420, 1380));  // end is not
    TEST_ASSERT_FALSE(inWindow(100, 420, 1380));
}

void test_inWindow_wrapsPastMidnight() {
    TEST_ASSERT_TRUE(inWindow(1400, 1380, 420));   // 23:20 in 23:00 to 07:00
    TEST_ASSERT_TRUE(inWindow(100, 1380, 420));
    TEST_ASSERT_FALSE(inWindow(600, 1380, 420));
}

void test_inWindow_equalEndsIsEmpty() {
    TEST_ASSERT_FALSE(inWindow(0, 600, 600));
    TEST_ASSERT_FALSE(inWindow(600, 600, 600));
}

void test_inHoursInclusive() {
    TEST_ASSERT_TRUE(inHoursInclusive(8, 8, 22));
    TEST_ASSERT_TRUE(inHoursInclusive(22, 8, 22));  // last hour is included
    TEST_ASSERT_FALSE(inHoursInclusive(23, 8, 22));
    TEST_ASSERT_TRUE(inHoursInclusive(23, 22, 6));  // wraps midnight
    TEST_ASSERT_TRUE(inHoursInclusive(3, 22, 6));
    TEST_ASSERT_FALSE(inHoursInclusive(12, 22, 6));
}

void test_circularDistance() {
    TEST_ASSERT_EQUAL_INT(0, circularDistance(5, 5, 198));
    TEST_ASSERT_EQUAL_INT(3, circularDistance(10, 13, 198));
    TEST_ASSERT_EQUAL_INT(2, circularDistance(0, 196, 198));  // round the end of the ring
    TEST_ASSERT_EQUAL_INT(99, circularDistance(0, 99, 198));
}

void test_nearHand() {
    TEST_ASSERT_TRUE(nearHand(50, 198, 50, 120));    // on the hour hand
    TEST_ASSERT_TRUE(nearHand(52, 198, 50, 120));    // hour hand covers 2 either side
    TEST_ASSERT_FALSE(nearHand(53, 198, 50, 120));
    TEST_ASSERT_TRUE(nearHand(121, 198, 50, 120));   // minute hand covers 1 either side
    TEST_ASSERT_FALSE(nearHand(122, 198, 50, 120));
    TEST_ASSERT_TRUE(nearHand(1, 198, 197, 100));    // wraps round the ring
    TEST_ASSERT_FALSE(nearHand(50, 198, -10, -10));  // hands not drawn
}

void test_utcTimeOf_breaksATimeIntoParts() {
    struct tm t;
    utcTimeOf(1797508800, t);  // 17 December 2026, 12:00 UTC
    TEST_ASSERT_EQUAL_INT(2026, t.tm_year + 1900);
    TEST_ASSERT_EQUAL_INT(12, t.tm_mon + 1);
    TEST_ASSERT_EQUAL_INT(17, t.tm_mday);
    TEST_ASSERT_EQUAL_INT(12, t.tm_hour);
    TEST_ASSERT_EQUAL_INT(0, t.tm_min);
    TEST_ASSERT_EQUAL_INT(350, t.tm_yday);  // the 351st day of the year, counting from 0
}

void test_makeTimezone() {
    char tz[24];
    makeTimezone(0, tz, sizeof(tz));    TEST_ASSERT_EQUAL_STRING("UTC-0:00", tz);
    makeTimezone(60, tz, sizeof(tz));   TEST_ASSERT_EQUAL_STRING("UTC-1:00", tz);
    makeTimezone(330, tz, sizeof(tz));  TEST_ASSERT_EQUAL_STRING("UTC-5:30", tz);
    makeTimezone(-300, tz, sizeof(tz)); TEST_ASSERT_EQUAL_STRING("UTC+5:00", tz);
    makeTimezone(-210, tz, sizeof(tz)); TEST_ASSERT_EQUAL_STRING("UTC+3:30", tz);
}

// --- moon -----------------------------------------------------------------

void test_moonPhase_knownDates() {
    float newMoon = calculateMoonPhase(947182440);  // 6 Jan 2000, 18:14 UTC
    TEST_ASSERT_TRUE(newMoon < 0.002f || newMoon > 0.998f);
    TEST_ASSERT_FLOAT_WITHIN(0.03, 0.5, calculateMoonPhase(1798075680));  // full moon 24 Dec 2026
    float quarter = calculateMoonPhase(1797508800);                       // 17 Dec 2026, first quarter
    TEST_ASSERT_TRUE(quarter > 0.22f && quarter < 0.30f);
}

void test_newMoonTime_agreesWithAlmanac() {
    // new moons worked out by other software (astronomy-engine)
    const int moons[][5] = { {2026,1,18,19,52}, {2026,8,12,17,37}, {2026,12,9,0,52}, {2027,8,2,10,5},
                             {2027,12,27,20,12}, {2035,8,3,17,12}, {2045,12,8,11,41} };
    for (auto &m : moons) {
        long long expected = utc(m[0], m[1], m[2], m[3], m[4]), best = 1LL << 40;
        for (long n = 300; n < 600; n++) {
            long long diff = llabs((long long)newMoonTime(n) - expected);
            if (diff < best) best = diff;
        }
        TEST_ASSERT_TRUE(best <= 5 * 60);
    }
}

void test_moonPhase_matchesTheRealMoons() {
    // 1980 to 2060. The month is not divided evenly: a full moon can be a day off the middle
    for (long n = -247; n < 750; n++) {
        time_t start = newMoonTime(n), full = fullMoonTime(n), end = newMoonTime(n + 1);
        TEST_ASSERT_TRUE(start < full && full < end);
        TEST_ASSERT_FLOAT_WITHIN(0.0001, 0.0, calculateMoonPhase(start));
        TEST_ASSERT_FLOAT_WITHIN(0.0001, 0.25, calculateMoonPhase(start + (full - start) / 2));
        TEST_ASSERT_FLOAT_WITHIN(0.0001, 0.5, calculateMoonPhase(full - 1));
        TEST_ASSERT_FLOAT_WITHIN(0.0001, 0.5, calculateMoonPhase(full));
        TEST_ASSERT_FLOAT_WITHIN(0.0001, 0.75, calculateMoonPhase(full + (end - full) / 2));
        TEST_ASSERT_TRUE(calculateMoonPhase(end - 60) > 0.999f);
    }
}

void test_moonPhase_alwaysBetweenZeroAndOne() {
    for (time_t t = 0; t < 2000000000; t += 86400 * 13) {
        float p = calculateMoonPhase(t);
        TEST_ASSERT_TRUE(p >= 0.0f && p < 1.0f);
    }
}

void test_liveMoonAngle_london_17Dec2026() {
    TEST_ASSERT_FLOAT_WITHIN(3, 97, getLiveMoonAngle(51.5f, -0.1f, 1797526800));   // 17:00 UTC
    TEST_ASSERT_FLOAT_WITHIN(3, 132, getLiveMoonAngle(51.5f, -0.1f, 1797537600));  // 20:00 UTC
    TEST_ASSERT_FLOAT_WITHIN(3, 150, getLiveMoonAngle(51.5f, -0.1f, 1797548400));  // 23:00 UTC
}

void test_liveMoonAngle_inRange() {
    for (time_t t = 1700000000; t < 1700000000 + 86400 * 40; t += 5000) {
        float a = getLiveMoonAngle(55.86f, -4.25f, t);
        TEST_ASSERT_TRUE(a >= 0.0f && a < 360.0f);
    }
}

// --- dawn and dusk ----------------------------------------------------------

void test_twilight_london_winter() {
    int dawn, dusk;
    TEST_ASSERT_EQUAL_INT(TWILIGHT_NORMAL, civilTwilight(51.5f, -0.1f, 350, 0, dawn, dusk));  // 17 Dec, GMT
    TEST_ASSERT_INT_WITHIN(2, 441, dawn);  // 07:21
    TEST_ASSERT_INT_WITHIN(2, 992, dusk);  // 16:32
}

void test_twilight_london_summer_usesOffset() {
    int dawn, dusk;
    civilTwilight(51.5f, -0.1f, 171, 60, dawn, dusk);  // 21 Jun, BST
    TEST_ASSERT_INT_WITHIN(2, 235, dawn);   // 03:55
    TEST_ASSERT_INT_WITHIN(2, 1329, dusk);  // 22:09
}

void test_twilight_glasgow_winter() {
    int dawn, dusk;
    civilTwilight(55.86f, -4.25f, 350, 0, dawn, dusk);
    TEST_ASSERT_INT_WITHIN(2, 476, dawn);  // 07:56
    TEST_ASSERT_INT_WITHIN(2, 990, dusk);  // 16:30
}

void test_twilight_midnightSunAndPolarNight() {
    int dawn, dusk;
    TEST_ASSERT_EQUAL_INT(TWILIGHT_NEVER_DARK, civilTwilight(70.0f, 0.0f, 171, 0, dawn, dusk));
    TEST_ASSERT_EQUAL_INT(0, dawn);
    TEST_ASSERT_EQUAL_INT(1440, dusk);
    TEST_ASSERT_EQUAL_INT(TWILIGHT_NEVER_LIGHT, civilTwilight(80.0f, 0.0f, 355, 0, dawn, dusk));
}

void test_twilight_timesStayWithinTheDay() {
    for (int day = 0; day < 365; day += 7) {
        int dawn, dusk;
        if (civilTwilight(51.5f, -0.1f, day, 60, dawn, dusk) == TWILIGHT_NORMAL) {
            TEST_ASSERT_TRUE(dawn >= 0 && dawn < 1440 && dusk >= 0 && dusk < 1440);
        }
    }
}

// --- gradual brightness --------------------------------------------------------

void test_brightness_dayAndNight() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.1, rampedBrightness(200, 441, 992, 1.0f, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, rampedBrightness(700, 441, 992, 1.0f, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.1, rampedBrightness(1200, 441, 992, 1.0f, 0.1f));
}

void test_brightness_rampsUpAtDawn() {
    TEST_ASSERT_FLOAT_WITHIN(0.005, 0.1, rampedBrightness(436, 441, 992, 1.0f, 0.1f));   // 07:16
    TEST_ASSERT_FLOAT_WITHIN(0.01, 0.316, rampedBrightness(441, 441, 992, 1.0f, 0.1f));  // 07:21
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, rampedBrightness(446, 441, 992, 1.0f, 0.1f));   // 07:26
    float before = 0;
    for (int t = 436; t <= 446; t++) {  // never goes down while rising
        float b = rampedBrightness(t, 441, 992, 1.0f, 0.1f);
        TEST_ASSERT_TRUE(b >= before);
        before = b;
    }
}

void test_brightness_rampsDownAtDusk() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, rampedBrightness(987, 441, 992, 1.0f, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.01, 0.316, rampedBrightness(992, 441, 992, 1.0f, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.1, rampedBrightness(997, 441, 992, 1.0f, 0.1f));
}

void test_brightness_nightZeroRampsInAStraightLine() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.5, rampedBrightness(441, 441, 992, 1.0f, 0.0f));
}

void test_brightness_rampWrapsAcrossMidnight() {
    // day starts at 00:02: the ramp starts the evening before
    float b = rampedBrightness(1439, 2, 1000, 1.0f, 0.1f);
    TEST_ASSERT_TRUE(b > 0.1f && b < 1.0f);
}

void test_brightness_neverDarkStaysDay() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, rampedBrightness(0, 0, 1440, 1.0f, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, rampedBrightness(720, 0, 1440, 1.0f, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, rampedBrightness(1439, 0, 1440, 1.0f, 0.1f));
}

void test_brightness_neverLightStaysNight() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.1, rampedBrightness(720, 0, 0, 1.0f, 0.1f));
}


// --- drawing the ring ------------------------------------------------------------------

void test_hexToRgb() {
    RGBColor c = hexToRgb("#FF8000");
    TEST_ASSERT_EQUAL_INT(255, c.r);
    TEST_ASSERT_EQUAL_INT(128, c.g);
    TEST_ASSERT_EQUAL_INT(0, c.b);
    RGBColor bad = hexToRgb("FF8000");  // no '#'
    TEST_ASSERT_EQUAL_INT(0, bad.r + bad.g + bad.b);
}

void test_handPositions() {
    int h, m;
    mapTimeToLEDIndices(12, 0, 198, h, m);
    TEST_ASSERT_EQUAL_INT(99, h);  // both hands point up
    TEST_ASSERT_EQUAL_INT(99, m);
    mapTimeToLEDIndices(6, 0, 198, h, m);
    TEST_ASSERT_EQUAL_INT(0, h);   // the hour hand points down
    TEST_ASSERT_EQUAL_INT(99, m);
    mapTimeToLEDIndices(3, 0, 198, h, m);
    TEST_ASSERT_INT_WITHIN(1, 149, h);  // 3 o'clock is a quarter of the way round from the top
    mapTimeToLEDIndices(12, 30, 198, h, m);
    TEST_ASSERT_INT_WITHIN(1, 0, m);    // half past: minute hand points down
}

static int litCount(const RGBColor *buffer, int count) {
    int lit = 0;
    for (int i = 0; i < count; i++) if (buffer[i].r || buffer[i].g || buffer[i].b) lit++;
    return lit;
}

static ConfigSettings drawingConfig() {
    ConfigSettings c;
    setDefaultSettings(c);
    c.useManualArcAngle = true;  // so the result does not depend on today's date
    c.moonArcAngleOffset = 0;
    c.clockEnabled = false;
    return c;
}

void test_moonArc_newMoonIsDark() {
    static RGBColor buffer[198];
    ConfigSettings c = drawingConfig();
    generateLEDStripBuffer(12, 0, 0.0f, buffer, 198, c);
    TEST_ASSERT_EQUAL_INT(0, litCount(buffer, 198));
}

void test_moonArc_fullMoonLightsTheWholeRing() {
    static RGBColor buffer[198];
    ConfigSettings c = drawingConfig();
    generateLEDStripBuffer(12, 0, 0.5f, buffer, 198, c);
    TEST_ASSERT_EQUAL_INT(198, litCount(buffer, 198));
}

void test_moonArc_halfMoonLightsAboutHalfTheRing() {
    static RGBColor buffer[198];
    ConfigSettings c = drawingConfig();
    generateLEDStripBuffer(12, 0, 0.25f, buffer, 198, c);
    TEST_ASSERT_INT_WITHIN(25, 99, litCount(buffer, 198));  // the faded ends may be dark
    TEST_ASSERT_TRUE(buffer[99].r > 0);   // centred on the top
    TEST_ASSERT_EQUAL_INT(0, buffer[0].r);  // nothing at the bottom
}

void test_hands_areThreeLedsWideAndTheHourHandShowsEitherSideWhenTheyMeet() {
    static RGBColor buffer[198];
    ConfigSettings c = drawingConfig();
    c.clockEnabled = true;
    generateLEDStripBuffer(12, 0, 0.0f, buffer, 198, c);  // no moon, so only the hands are lit
    TEST_ASSERT_EQUAL_INT(255, buffer[99].g);   // minute hand (green) in the middle
    TEST_ASSERT_EQUAL_INT(255, buffer[98].g);
    TEST_ASSERT_EQUAL_INT(255, buffer[100].g);
    TEST_ASSERT_EQUAL_INT(255, buffer[97].r);   // hour hand (red) either side
    TEST_ASSERT_EQUAL_INT(255, buffer[101].r);
    TEST_ASSERT_EQUAL_INT(5, litCount(buffer, 198));

    generateLEDStripBuffer(3, 0, 0.0f, buffer, 198, c);   // apart: 3 + 3 LEDs
    TEST_ASSERT_EQUAL_INT(6, litCount(buffer, 198));
}

void test_buffer_everyRingSizeStaysInside() {
    static RGBColor box[NUM_LEDS + 20];
    ConfigSettings c = drawingConfig();
    for (int count = MIN_LED_COUNT; count <= NUM_LEDS; count++) {
        for (int minute = 0; minute < 720; minute += 7) {
            for (RGBColor &p : box) p = {1, 2, 3};
            generateLEDStripBuffer(minute / 60, minute % 60, 0.5f, box + 10, count, c);
            TEST_ASSERT_EQUAL_INT(count, litCount(box + 10, count));  // full moon lights every LED
            for (int g = 0; g < 10; g++) {
                TEST_ASSERT_EQUAL_INT(1, box[g].r);
                TEST_ASSERT_EQUAL_INT(1, box[10 + count + g].r);
            }
        }
    }
}

void test_specialDate_everyYearOrOneYear() {
    SpecialDate every = {7, 4, "#FF0000", 0};
    TEST_ASSERT_TRUE(specialDateMatches(every, 7, 4, 2027));
    TEST_ASSERT_TRUE(specialDateMatches(every, 7, 4, 2031));
    TEST_ASSERT_FALSE(specialDateMatches(every, 7, 5, 2027));
    SpecialDate once = {7, 4, "#FF0000", 2027};
    TEST_ASSERT_TRUE(specialDateMatches(once, 7, 4, 2027));
    TEST_ASSERT_FALSE(specialDateMatches(once, 7, 4, 2028));
    TEST_ASSERT_FALSE(specialDateMatches(once, 8, 4, 2027));
    SpecialDate unused = {0, 0, "#FF0000", 0};
    TEST_ASSERT_FALSE(specialDateMatches(unused, 1, 1, 2027));
}

void test_snow_chanceFromTheHoursWithSnow() {
    int chance[3] = {20, 60, 40};
    float snowfall[3] = {0, 0.4f, 0};
    int code[3] = {3, 73, 3};
    TEST_ASSERT_EQUAL(60, highestSnowChance(chance, snowfall, code, 3));
    float none[3] = {0, 0, 0};
    int cloudy[3] = {3, 3, 61};  // overcast, rain
    TEST_ASSERT_EQUAL(0, highestSnowChance(chance, none, cloudy, 3));   // a forecast with no snow is 0, not unknown
    int showers[3] = {0, 0, 85};
    TEST_ASSERT_EQUAL(40, highestSnowChance(chance, none, showers, 3)); // a snow shower code counts even with no amount
    TEST_ASSERT_EQUAL(0, highestSnowChance(chance, snowfall, code, 0));
}

void test_hands_hiddenWhenTheClockIsOff() {
    static RGBColor buffer[198];
    ConfigSettings c = drawingConfig();
    c.clockEnabled = false;
    generateLEDStripBuffer(12, 0, 0.0f, buffer, 198, c);
    TEST_ASSERT_EQUAL_INT(0, litCount(buffer, 198));
}

void test_brightness_followsTheSettings() {
    ConfigSettings c;
    setDefaultSettings(c);
    c.useManualDayNight = true;
    c.dayStartMinutes = 420;    // 07:00
    c.nightStartMinutes = 1140; // 19:00
    c.brightnessDay = 0.9f;
    c.brightnessNight = 0.2f;
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.9, calculateCurrentBrightness(12, 0, c));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.2, calculateCurrentBrightness(2, 0, c));
    float dawn = calculateCurrentBrightness(7, 0, c);  // in the middle of the gradual change
    TEST_ASSERT_TRUE(dawn > 0.2f && dawn < 0.9f);
}

void test_ringLength_scalesWithTheRing() {
    for (int length = 1; length < 80; length++) TEST_ASSERT_EQUAL_INT(length, ringLength(length, DESIGN_LEDS));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, ringScale(DESIGN_LEDS));
    TEST_ASSERT_EQUAL_INT(11, ringLength(35, 60));   // the moon's soft ends
    TEST_ASSERT_EQUAL_INT(45, ringLength(35, 255));
    TEST_ASSERT_EQUAL_INT(1, ringLength(1, 60));     // never disappears
}

void test_ringSize_staysWithinTheArrays() {
    ConfigSettings c;
    c.ledCount = 0;    TEST_ASSERT_EQUAL_INT(MIN_LED_COUNT, ringSize(c));
    c.ledCount = 9999; TEST_ASSERT_EQUAL_INT(NUM_LEDS, ringSize(c));
    c.ledCount = 120;  TEST_ASSERT_EQUAL_INT(120, ringSize(c));
}

void test_moon_softEndsSuitTheRing() {
    // a half moon must reach full strength in its middle on every ring
    ConfigSettings c = drawingConfig();
    static RGBColor buffer[NUM_LEDS];
    for (int count = MIN_LED_COUNT; count <= NUM_LEDS; count++) {
        generateLEDStripBuffer(12, 0, 0.25f, buffer, count, c);
        int brightest = 0;
        for (int i = 0; i < count; i++) if (buffer[i].b > brightest) brightest = buffer[i].b;
        RGBColor moon = hexToRgb(c.colorMoon);
        TEST_ASSERT_INT_WITHIN(1, moon.b / 2, brightest);
    }
}

static Moment momentAt(int hour, int minute) {
    Moment m;
    m.known = true;
    m.brightness = 0.5f;
    m.local.tm_year = 126;
    m.local.tm_yday = 100;
    m.local.tm_hour = hour;
    m.local.tm_min = minute;
    return m;
}

void test_mayPlay_whatStopsAnEffect() {
    Moment m = momentAt(12, 0);
    TEST_ASSERT_TRUE(mayPlay(m, 8, 22));
    TEST_ASSERT_TRUE(mayPlay(m, 12, 12));
    TEST_ASSERT_FALSE(mayPlay(m, 13, 22));   // outside the hours
    TEST_ASSERT_FALSE(mayPlay(m, 20, 7));    // hours that run past midnight
    TEST_ASSERT_TRUE(mayPlay(momentAt(2, 0), 20, 7));
    m.brightness = 0;    TEST_ASSERT_FALSE(mayPlay(m, 8, 22));
    m = momentAt(12, 0); m.manual = true;  TEST_ASSERT_FALSE(mayPlay(m, 8, 22));
    m = momentAt(12, 0); m.known = false;  TEST_ASSERT_FALSE(mayPlay(m, 8, 22));
}

void test_schedule_playsOnceAMinute() {
    Schedule s;
    Moment m = momentAt(12, 5);
    TEST_ASSERT_FALSE(s.due(m, false, 8, 22));   // not one of its minutes
    TEST_ASSERT_TRUE(s.due(m, true, 8, 22));
    TEST_ASSERT_TRUE(s.due(m, true, 8, 22));     // still due until it has played
    s.played(m);
    TEST_ASSERT_FALSE(s.due(m, true, 8, 22));
    m.local.tm_sec = 40;
    TEST_ASSERT_FALSE(s.due(m, true, 8, 22));
    TEST_ASSERT_TRUE(s.due(momentAt(12, 20), true, 8, 22));
    m.local.tm_yday++;                           // the same time tomorrow
    TEST_ASSERT_TRUE(s.due(m, true, 8, 22));
}

int main(int, char **) {
    setvbuf(stdout, nullptr, _IONBF, 0);  // show every line straight away, even if a test aborts
    UNITY_BEGIN();
    RUN_TEST(test_inWindow_plain);
    RUN_TEST(test_inWindow_wrapsPastMidnight);
    RUN_TEST(test_inWindow_equalEndsIsEmpty);
    RUN_TEST(test_inHoursInclusive);
    RUN_TEST(test_circularDistance);
    RUN_TEST(test_nearHand);
    RUN_TEST(test_utcTimeOf_breaksATimeIntoParts);
    RUN_TEST(test_makeTimezone);
    RUN_TEST(test_moonPhase_knownDates);
    RUN_TEST(test_newMoonTime_agreesWithAlmanac);
    RUN_TEST(test_moonPhase_matchesTheRealMoons);
    RUN_TEST(test_moonPhase_alwaysBetweenZeroAndOne);
    RUN_TEST(test_liveMoonAngle_london_17Dec2026);
    RUN_TEST(test_liveMoonAngle_inRange);
    RUN_TEST(test_twilight_london_winter);
    RUN_TEST(test_twilight_london_summer_usesOffset);
    RUN_TEST(test_twilight_glasgow_winter);
    RUN_TEST(test_twilight_midnightSunAndPolarNight);
    RUN_TEST(test_twilight_timesStayWithinTheDay);
    RUN_TEST(test_brightness_dayAndNight);
    RUN_TEST(test_brightness_rampsUpAtDawn);
    RUN_TEST(test_brightness_rampsDownAtDusk);
    RUN_TEST(test_brightness_nightZeroRampsInAStraightLine);
    RUN_TEST(test_brightness_rampWrapsAcrossMidnight);
    RUN_TEST(test_brightness_neverDarkStaysDay);
    RUN_TEST(test_brightness_neverLightStaysNight);
    RUN_TEST(test_hexToRgb);
    RUN_TEST(test_handPositions);
    RUN_TEST(test_moonArc_newMoonIsDark);
    RUN_TEST(test_moonArc_fullMoonLightsTheWholeRing);
    RUN_TEST(test_moonArc_halfMoonLightsAboutHalfTheRing);
    RUN_TEST(test_hands_areThreeLedsWideAndTheHourHandShowsEitherSideWhenTheyMeet);
    RUN_TEST(test_specialDate_everyYearOrOneYear);
    RUN_TEST(test_wifi_startUp);
    RUN_TEST(test_wifi_dropoutKeepsTheClockRunning);
    RUN_TEST(test_wifi_newAddressIsShown);
    RUN_TEST(test_ringIndex_isAlwaysOnTheRing);
    RUN_TEST(test_buffer_everyRingSizeStaysInside);
    RUN_TEST(test_minuteStamp_differsEachMinuteAndDay);
    RUN_TEST(test_fullMoonTime_agreesWithTheTable);
    RUN_TEST(test_fullMoonNight_earlyMorning);
    RUN_TEST(test_fullMoonNight_evening);
    RUN_TEST(test_fullMoonNight_oneNightEveryMonth);
    RUN_TEST(test_snow_chanceFromTheHoursWithSnow);
    RUN_TEST(test_hands_hiddenWhenTheClockIsOff);
    RUN_TEST(test_brightness_followsTheSettings);
    RUN_TEST(test_ringLength_scalesWithTheRing);
    RUN_TEST(test_ringSize_staysWithinTheArrays);
    RUN_TEST(test_moon_softEndsSuitTheRing);
    RUN_TEST(test_mayPlay_whatStopsAnEffect);
    RUN_TEST(test_schedule_playsOnceAMinute);
    return UNITY_END();
}
