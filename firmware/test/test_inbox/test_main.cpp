#include <unity.h>
#include <string.h>
#include "Inbox.h"
#include "Settings.h"

// Stands in for the real lock, and notices if it is ever taken twice or left locked
static int held, timesLocked;
static bool misused;
struct FakeLock {
    void lock() { if (held++) misused = true; timesLocked++; }
    void unlock() { if (--held) misused = true; }
};
typedef Inbox<FakeLock> TestInbox;

static ConfigSettings config;
static Requests requests;

void setUp(void) {
    held = timesLocked = 0;
    misused = false;
    setDefaultSettings(config);
    requests = Requests();
}
void tearDown(void) {
    TEST_ASSERT_EQUAL_INT(0, held);
    TEST_ASSERT_FALSE(misused);
}

static void save(TestInbox &inbox, const char *json) {
    StaticJsonDocument<512> doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, json));
    JsonObject object = doc.as<JsonObject>();
    inbox.changeSettings([&object](ConfigSettings &s) { applySettingsJson(object, s); });
}

void test_nothingWaitingAtFirst() {
    TestInbox inbox;
    inbox.begin(config);
    TEST_ASSERT_FALSE(inbox.collect(config, requests));
    for (bool asked : requests.asked) TEST_ASSERT_FALSE(asked);
    TEST_ASSERT_EQUAL_INT(DEFAULT_LED_COUNT, inbox.settings().ledCount);
}

void test_aSaveWaitsUntilCollected() {
    TestInbox inbox;
    inbox.begin(config);
    save(inbox, "{\"ledCount\":120,\"colorHour\":\"#123456\"}");
    TEST_ASSERT_EQUAL_INT(DEFAULT_LED_COUNT, config.ledCount);        // the picture being drawn is untouched
    TEST_ASSERT_EQUAL_INT(120, inbox.settings().ledCount);            // but the web page sees its save at once
    TEST_ASSERT_TRUE(inbox.collect(config, requests));
    TEST_ASSERT_EQUAL_INT(120, config.ledCount);
    TEST_ASSERT_EQUAL_STRING("#123456", config.colorHour);
    TEST_ASSERT_FALSE(inbox.collect(config, requests));               // only once
}

void test_changesFromTwoPlacesAreBothKept() {
    TestInbox inbox;
    inbox.begin(config);
    save(inbox, "{\"ledCount\":120}");
    inbox.changeSettings([](ConfigSettings &s) { s.tzOffsetMinutes = 60; });
    save(inbox, "{\"rainSeconds\":12}");
    TEST_ASSERT_TRUE(inbox.collect(config, requests));
    TEST_ASSERT_EQUAL_INT(120, config.ledCount);
    TEST_ASSERT_EQUAL_INT(60, config.tzOffsetMinutes);
    TEST_ASSERT_EQUAL_INT(12, config.rainSeconds);
}

void test_theLastRequestCounts() {
    TestInbox inbox;
    inbox.begin(config);
    inbox.ask(ASK_TIMER, 600);
    inbox.ask(ASK_TIMER, 0);
    inbox.ask(ASK_POWER, 1);
    inbox.collect(config, requests);
    TEST_ASSERT_TRUE(requests.asked[ASK_TIMER]);     // a cancel is a request too
    TEST_ASSERT_EQUAL_INT(0, requests.value[ASK_TIMER]);
    TEST_ASSERT_EQUAL_INT(1, requests.value[ASK_POWER]);
    TEST_ASSERT_FALSE(requests.asked[ASK_DEMO]);
    inbox.collect(config, requests);
    TEST_ASSERT_FALSE(requests.asked[ASK_TIMER]);    // only once
}

void test_newWiFiIsCollectedWithItsRestart() {
    TestInbox inbox;
    inbox.begin(config);
    save(inbox, "{\"wifiSsid\":\"Home\"}");
    inbox.ask(ASK_RESTART);
    TEST_ASSERT_TRUE(inbox.collect(config, requests));  // so it is saved before the restart
    TEST_ASSERT_TRUE(requests.asked[ASK_RESTART]);
    TEST_ASSERT_EQUAL_STRING("Home", config.wifiSsid);
}

void test_statusForTheWebPage() {
    TestInbox inbox;
    inbox.begin(config);
    TEST_ASSERT_TRUE(inbox.isOn());
    TEST_ASSERT_EQUAL_INT(0, inbox.timerLeft());
    inbox.ask(ASK_TIMER, 300);
    TEST_ASSERT_EQUAL_INT(300, inbox.timerLeft());   // shown before the main loop has seen it
    inbox.collect(config, requests);
    ClockStatus status;
    status.on = false;
    status.timerLeft = 299;
    inbox.publish(status);
    TEST_ASSERT_FALSE(inbox.isOn());
    TEST_ASSERT_EQUAL_INT(299, inbox.timerLeft());
    inbox.ask(ASK_TIMER, 0);
    TEST_ASSERT_EQUAL_INT(0, inbox.timerLeft());     // a cancel shows at once too
    TEST_ASSERT_TRUE(timesLocked > 8);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_nothingWaitingAtFirst);
    RUN_TEST(test_aSaveWaitsUntilCollected);
    RUN_TEST(test_changesFromTwoPlacesAreBothKept);
    RUN_TEST(test_theLastRequestCounts);
    RUN_TEST(test_newWiFiIsCollectedWithItsRestart);
    RUN_TEST(test_statusForTheWebPage);
    return UNITY_END();
}
