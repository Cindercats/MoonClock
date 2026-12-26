#include <unity.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Pagan.h"

void setUp(void) { paganClearFetched(); }
void tearDown(void) {}

void test_table_isSortedAndValid() {
    TEST_ASSERT_TRUE(kPaganTableCount > 100);
    for (int i = 0; i < kPaganTableCount; i++) {
        const PaganEvent &e = kPaganTable[i];
        TEST_ASSERT_TRUE(e.year >= kPaganFirstYear && e.year <= kPaganLastYear);
        TEST_ASSERT_TRUE(e.month >= 1 && e.month <= 12 && e.day >= 1 && e.day <= 31);
        TEST_ASSERT_TRUE(e.hour < 24 && e.minute < 60);
        TEST_ASSERT_TRUE(e.kind < PAGAN_KIND_COUNT);
        if (i > 0) {
            const PaganEvent &p = kPaganTable[i - 1];
            long a = ((p.year * 13L + p.month) * 32 + p.day) * 1440L + p.hour * 60 + p.minute;
            long b = ((e.year * 13L + e.month) * 32 + e.day) * 1440L + e.hour * 60 + e.minute;
            TEST_ASSERT_TRUE(a <= b);
        }
    }
}

void test_everyYearHasFourSeasons() {
    for (int y = kPaganFirstYear; y <= kPaganLastYear; y++) {
        int seen[PAGAN_KIND_COUNT] = {0};
        for (int i = 0; i < kPaganTableCount; i++) if (kPaganTable[i].year == y) seen[kPaganTable[i].kind]++;
        TEST_ASSERT_EQUAL_INT(1, seen[PAGAN_YULE]);
        TEST_ASSERT_EQUAL_INT(1, seen[PAGAN_OSTARA]);
        TEST_ASSERT_EQUAL_INT(1, seen[PAGAN_LITHA]);
        TEST_ASSERT_EQUAL_INT(1, seen[PAGAN_MABON]);
    }
}

void test_seasons_2026_inLondon() {
    TEST_ASSERT_EQUAL_INT(PAGAN_OSTARA, paganToday(2026, 3, 20, 0));
    TEST_ASSERT_EQUAL_INT(PAGAN_LITHA, paganToday(2026, 6, 21, 60));
    TEST_ASSERT_EQUAL_INT(PAGAN_MABON, paganToday(2026, 9, 23, 60));
    TEST_ASSERT_EQUAL_INT(PAGAN_YULE, paganToday(2026, 12, 21, 0));
}

void test_fixedDays() {
    TEST_ASSERT_EQUAL_INT(PAGAN_SAMHAIN, paganToday(2026, 10, 31, 0));
    TEST_ASSERT_EQUAL_INT(PAGAN_IMBOLC, paganToday(2027, 2, 1, 0));
    TEST_ASSERT_EQUAL_INT(PAGAN_BELTANE, paganToday(2027, 5, 1, 60));
    TEST_ASSERT_EQUAL_INT(PAGAN_LUGHNASADH, paganToday(2026, 8, 1, 60));
}

void test_ordinaryDaysAreNothing() {
    TEST_ASSERT_EQUAL_INT(-1, paganToday(2026, 12, 20, 0));
    TEST_ASSERT_EQUAL_INT(-1, paganToday(2026, 7, 14, 60));
}

void test_moonEvents() {
    // listed on the date the night begins
    TEST_ASSERT_EQUAL_INT(PAGAN_BLOOD, paganToday(2026, 3, 2, 0));    // 11:33 on the 3rd
    TEST_ASSERT_EQUAL_INT(PAGAN_BLUE, paganToday(2026, 5, 30, 60));   // 09:45 on the 31st
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganToday(2026, 12, 23, 0));  // 01:28 on the 24th
    TEST_ASSERT_EQUAL_INT(-1, paganToday(2026, 12, 24, 0));
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganToday(2026, 11, 24, 0));
}

void test_earlyMorningMoonPlaysTheWholeNightBefore() {
    // supermoon at 05:28 on 24 December 2026, four hours east of UTC
    const int tz = 240;
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 12, 23, 5 * 60, tz, true, false));            // the night before that
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 12, 23, 15 * 60, tz, false, true));           // still daylight
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganNow(2026, 12, 23, 18 * 60, tz, true, true));   // dusk
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganNow(2026, 12, 23, 1439, tz, true, false));
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganNow(2026, 12, 24, 0, tz, true, false));        // across midnight
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganNow(2026, 12, 24, 6 * 60, tz, true, false));   // until dawn
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 12, 24, 9 * 60, tz, false, true));
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 12, 24, 18 * 60, tz, true, true));            // not the next night
}

void test_eveningMoonPlaysUntilTheNextMorning() {
    // supermoon at 20:54 on 24 November 2026, six hours east of UTC
    const int tz = 360;
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 11, 24, 5 * 60, tz, true, false));            // not the night before
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganNow(2026, 11, 24, 18 * 60, tz, true, true));
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, paganNow(2026, 11, 25, 6 * 60, tz, true, false));
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 11, 25, 18 * 60, tz, true, true));
}

void test_moonNightAcrossNewYear() {
    // blood moon at 16:51 on 31 December 2028
    TEST_ASSERT_EQUAL_INT(PAGAN_BLOOD, paganNow(2028, 12, 31, 20 * 60, 0, true, true));
    TEST_ASSERT_EQUAL_INT(PAGAN_BLOOD, paganNow(2029, 1, 1, 6 * 60, 0, true, false));
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2029, 1, 1, 20 * 60, 0, true, true));
}

void test_festivalsGoByDateAndHours() {
    TEST_ASSERT_EQUAL_INT(PAGAN_SAMHAIN, paganNow(2026, 10, 31, 9 * 60, 0, false, true));
    TEST_ASSERT_EQUAL_INT(PAGAN_SAMHAIN, paganNow(2026, 10, 31, 20 * 60, 0, true, true));
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 10, 31, 23 * 60, 0, true, false));
    TEST_ASSERT_EQUAL_INT(-1, paganNow(2026, 11, 1, 6 * 60, 0, true, true));
}

void test_bloodMoonBeatsBlueMoon() {
    // 31 December 2028 has both
    TEST_ASSERT_EQUAL_INT(PAGAN_BLOOD, paganToday(2028, 12, 31, 0));
}

void test_timeZoneMovesTheDate() {
    // the September 2026 equinox is at 00:05 UTC on the 23rd
    TEST_ASSERT_EQUAL_INT(PAGAN_MABON, paganToday(2026, 9, 23, 0));
    TEST_ASSERT_EQUAL_INT(PAGAN_MABON, paganToday(2026, 9, 22, -300));  // the evening before, in New York
    TEST_ASSERT_EQUAL_INT(-1, paganToday(2026, 9, 22, 0));
    TEST_ASSERT_EQUAL_INT(-1, paganToday(2026, 9, 23, -300));
}

void test_formulaAgreesWithTable() {
    // used for years the table does not cover, so it must be close
    const int kinds[4] = { PAGAN_YULE, PAGAN_OSTARA, PAGAN_LITHA, PAGAN_MABON };
    for (int y = kPaganFirstYear; y <= kPaganLastYear; y++) {
        for (int kind : kinds) {
            for (int i = 0; i < kPaganTableCount; i++) {
                const PaganEvent &e = kPaganTable[i];
                if (e.year != y || e.kind != kind) continue;
                int m, d, h, mi;
                TEST_ASSERT_TRUE(paganSeasonEstimate(y, kind, m, d, h, mi));
                int diff = ((m - e.month) * 31 + (d - e.day)) * 1440 + (h - e.hour) * 60 + (mi - e.minute);
                if (abs(diff) > 90) printf("   %d %s: formula is %d minutes out\n", y, paganName(kind), diff);
                TEST_ASSERT_TRUE(abs(diff) <= 90);
            }
        }
    }
}

void test_yearsBeyondTheTableStillGetSeasons() {
    int m, d, h, mi;
    TEST_ASSERT_TRUE(paganSeason(2060, PAGAN_YULE, m, d, h, mi));
    TEST_ASSERT_EQUAL_INT(12, m);
    TEST_ASSERT_TRUE(d == 21 || d == 22);
    TEST_ASSERT_TRUE(paganToday(2060, m, d, 0) == PAGAN_YULE);
}

static const char *kGoodReply =
    "{\"apiversion\":\"4.0.1\",\"year\":2027,\"data\":["
    "{\"phenom\":\"Perihelion\",\"month\":1,\"day\":3,\"year\":2027,\"time\":\"01:00\"},"
    "{\"phenom\":\"Equinox\",\"month\":3,\"day\":20,\"year\":2027,\"time\":\"20:25\"},"
    "{\"phenom\":\"Solstice\",\"month\":6,\"day\":21,\"year\":2027,\"time\":\"14:11\"},"
    "{\"phenom\":\"Aphelion\",\"month\":7,\"day\":5,\"year\":2027,\"time\":\"05:00\"},"
    "{\"phenom\":\"Equinox\",\"month\":9,\"day\":23,\"year\":2027,\"time\":\"06:02\"},"
    "{\"phenom\":\"Solstice\",\"month\":12,\"day\":21,\"year\":2027,\"time\":\"02:42\"}]}";

void test_fetch_keepsTheFourSeasonsAndIgnoresTheRest() {
    TEST_ASSERT_FALSE(paganHaveFetched(2027));
    TEST_ASSERT_EQUAL_INT(4, paganParseSeasonsJson(kGoodReply, 2027));
    TEST_ASSERT_TRUE(paganHaveFetched(2027));
    int m, d, h, mi;
    TEST_ASSERT_TRUE(paganSeason(2027, PAGAN_YULE, m, d, h, mi));
    TEST_ASSERT_EQUAL_INT(12, m); TEST_ASSERT_EQUAL_INT(21, d);
    TEST_ASSERT_EQUAL_INT(2, h); TEST_ASSERT_EQUAL_INT(42, mi);
}

void test_fetch_usesTheFetchedTime() {
    // a time a few minutes different from the table shows the fetched one is used
    const char *reply = "{\"data\":[{\"phenom\":\"Equinox\",\"month\":3,\"day\":20,\"year\":2027,\"time\":\"20:31\"}]}";
    TEST_ASSERT_EQUAL_INT(1, paganParseSeasonsJson(reply, 2027));
    int m, d, h, mi;
    paganSeason(2027, PAGAN_OSTARA, m, d, h, mi);
    TEST_ASSERT_EQUAL_INT(31, mi);
}

void test_fetch_rejectsWrongDates() {
    // three days out, wrong month, wrong year, wrong type
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"data\":[{\"phenom\":\"Equinox\",\"month\":3,\"day\":23,\"year\":2027,\"time\":\"20:25\"}]}", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"data\":[{\"phenom\":\"Equinox\",\"month\":4,\"day\":20,\"year\":2027,\"time\":\"20:25\"}]}", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"data\":[{\"phenom\":\"Equinox\",\"month\":3,\"day\":20,\"year\":2026,\"time\":\"14:46\"}]}", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"data\":[{\"phenom\":\"Solstice\",\"month\":3,\"day\":20,\"year\":2027,\"time\":\"20:25\"}]}", 2027));
    TEST_ASSERT_FALSE(paganHaveFetched(2027));
}

void test_fetch_survivesGarbage() {
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson(nullptr, 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("<html>Service unavailable</html>", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"error\":true}", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"data\":[{\"phenom\":\"Equinox\"},{\"month\":\"x\"},7,null]}", 2027));
    TEST_ASSERT_EQUAL_INT(0, paganParseSeasonsJson("{\"data\":[{\"phenom\":\"Equinox\",\"month\":3,\"day\":20,\"year\":2027,\"time\":\"25:99\"}]}", 2027));
}

void test_fetch_manyYearsDoNotOverflow() {
    for (int y = 2027; y < 2040; y++) {
        char json[200];
        int m, d, h, mi;
        paganSeasonEstimate(y, PAGAN_LITHA, m, d, h, mi);
        snprintf(json, sizeof json, "{\"data\":[{\"phenom\":\"Solstice\",\"month\":%d,\"day\":%d,\"year\":%d,\"time\":\"%02d:%02d\"}]}", m, d, y, h, mi);
        paganParseSeasonsJson(json, y);
    }
    TEST_ASSERT_TRUE(paganHaveFetched(2039));
}

void test_next() {
    int kind, y, m, d, days;
    TEST_ASSERT_TRUE(paganNext(2026, 12, 20, 0, kind, y, m, d, days));
    TEST_ASSERT_EQUAL_INT(PAGAN_YULE, kind);
    TEST_ASSERT_EQUAL_INT(1, days);
    TEST_ASSERT_TRUE(paganNext(2026, 12, 21, 0, kind, y, m, d, days));
    TEST_ASSERT_EQUAL_INT(0, days);
    TEST_ASSERT_TRUE(paganNext(2026, 12, 22, 0, kind, y, m, d, days));
    TEST_ASSERT_EQUAL_INT(PAGAN_SUPER, kind);  // the night of the 23rd
    TEST_ASSERT_EQUAL_INT(23, d);
    TEST_ASSERT_EQUAL_INT(1, days);
}

void test_names() {
    TEST_ASSERT_EQUAL_STRING("Samhain", paganName(PAGAN_SAMHAIN));
    TEST_ASSERT_EQUAL_STRING("Blood moon", paganName(PAGAN_BLOOD));
    TEST_ASSERT_EQUAL_STRING("", paganName(99));
}

int main(int, char **) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    UNITY_BEGIN();
    RUN_TEST(test_table_isSortedAndValid);
    RUN_TEST(test_everyYearHasFourSeasons);
    RUN_TEST(test_seasons_2026_inLondon);
    RUN_TEST(test_fixedDays);
    RUN_TEST(test_ordinaryDaysAreNothing);
    RUN_TEST(test_moonEvents);
    RUN_TEST(test_earlyMorningMoonPlaysTheWholeNightBefore);
    RUN_TEST(test_eveningMoonPlaysUntilTheNextMorning);
    RUN_TEST(test_moonNightAcrossNewYear);
    RUN_TEST(test_festivalsGoByDateAndHours);
    RUN_TEST(test_bloodMoonBeatsBlueMoon);
    RUN_TEST(test_timeZoneMovesTheDate);
    RUN_TEST(test_formulaAgreesWithTable);
    RUN_TEST(test_yearsBeyondTheTableStillGetSeasons);
    RUN_TEST(test_fetch_keepsTheFourSeasonsAndIgnoresTheRest);
    RUN_TEST(test_fetch_usesTheFetchedTime);
    RUN_TEST(test_fetch_rejectsWrongDates);
    RUN_TEST(test_fetch_survivesGarbage);
    RUN_TEST(test_fetch_manyYearsDoNotOverflow);
    RUN_TEST(test_next);
    RUN_TEST(test_names);
    return UNITY_END();
}
