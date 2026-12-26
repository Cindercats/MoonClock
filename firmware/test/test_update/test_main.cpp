#include <unity.h>
#include <string.h>
#include "UpdateCheck.h"

void setUp(void) {}
void tearDown(void) {}

// the start of a real ESP32-C3 program: header, then the application description
static void makeApp(uint8_t *b) {
    memset(b, 0, 64);
    b[0] = 0xE9;
    b[12] = 5;
    const uint8_t magic[4] = {0x32, 0x54, 0xCD, 0xAB};
    memcpy(b + 0x20, magic, 4);
}

void test_goodFileIsAccepted() { uint8_t b[64]; makeApp(b); TEST_ASSERT_EQUAL(FW_OK, checkFirmwareStart(b, 64)); }
void test_shortFile() { uint8_t b[64]; makeApp(b); TEST_ASSERT_EQUAL(FW_TOO_SHORT, checkFirmwareStart(b, 47)); }
void test_notAnImage() { uint8_t b[64]; makeApp(b); b[0] = 'P'; TEST_ASSERT_EQUAL(FW_NOT_IMAGE, checkFirmwareStart(b, 64)); }
void test_otherChip() { uint8_t b[64]; makeApp(b); b[12] = 9; TEST_ASSERT_EQUAL(FW_WRONG_CHIP, checkFirmwareStart(b, 64)); }
void test_fullInstallerImageIsRefused() { uint8_t b[64]; makeApp(b); memset(b + 0x20, 0, 4); TEST_ASSERT_EQUAL(FW_NOT_APP, checkFirmwareStart(b, 64)); }
void test_messagesExist() { for (int i = 0; i <= FW_NOT_APP; i++) TEST_ASSERT_TRUE(strlen(firmwareCheckMessage((FirmwareCheck)i)) > 1); }

void test_passwordRules() {
    TEST_ASSERT_TRUE(passwordAcceptable("abc123"));
    TEST_ASSERT_TRUE(passwordAcceptable("Moon!Clock#2026"));
    TEST_ASSERT_FALSE(passwordAcceptable("short"));
    TEST_ASSERT_FALSE(passwordAcceptable("has space1"));
    TEST_ASSERT_FALSE(passwordAcceptable("12345678901234567890123456789012x"));  // 33
    TEST_ASSERT_TRUE(passwordAcceptable("12345678901234567890123456789012"));    // 32
    TEST_ASSERT_FALSE(passwordAcceptable("caf\xC3\xA9pass"));                     // not plain ASCII
    TEST_ASSERT_FALSE(passwordAcceptable(""));
}

void test_passwordMatch() {
    TEST_ASSERT_TRUE(passwordsMatch("secret1", "secret1"));
    TEST_ASSERT_FALSE(passwordsMatch("secret1", "secret2"));
    TEST_ASSERT_FALSE(passwordsMatch("secret1", "secret"));
    TEST_ASSERT_FALSE(passwordsMatch("secret", "secret1"));
    TEST_ASSERT_FALSE(passwordsMatch("secret1", ""));
    TEST_ASSERT_FALSE(passwordsMatch("", "x"));
}

void test_lockout() {
    LoginGuard g;
    unsigned long t = 1000;
    for (int i = 0; i < 4; i++) { g.fail(t); TEST_ASSERT_FALSE(g.locked(t)); }
    g.fail(t);
    TEST_ASSERT_TRUE(g.locked(t + 59000));
    TEST_ASSERT_FALSE(g.locked(t + 60000));
    for (int i = 0; i < 4; i++) g.fail(t + 70000);   // the count starts again
    TEST_ASSERT_FALSE(g.locked(t + 70000));
    g.ok();
    g.fail(t + 80000);
    TEST_ASSERT_FALSE(g.locked(t + 80000));
}

void test_lockoutAcrossClockWrap() {
    LoginGuard g;
    unsigned long t = 0xFFFFFFFFUL - 100;
    for (int i = 0; i < 5; i++) g.fail(t);
    TEST_ASSERT_TRUE(g.locked(t + 50));
    TEST_ASSERT_FALSE(g.locked(t + 60001));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_goodFileIsAccepted);
    RUN_TEST(test_shortFile);
    RUN_TEST(test_notAnImage);
    RUN_TEST(test_otherChip);
    RUN_TEST(test_fullInstallerImageIsRefused);
    RUN_TEST(test_messagesExist);
    RUN_TEST(test_passwordRules);
    RUN_TEST(test_passwordMatch);
    RUN_TEST(test_lockout);
    RUN_TEST(test_lockoutAcrossClockWrap);
    return UNITY_END();
}
