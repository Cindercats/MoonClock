#include <stdio.h>
#include <assert.h>
#include "Engine.h"
#include "Config.h"

void test_hexToRgb() {
    RGBColor r = hexToRgb("#FF0000");
    assert(r.r == 255 && r.g == 0 && r.b == 0);

    RGBColor g = hexToRgb("#00FF00");
    assert(g.r == 0 && g.g == 255 && g.b == 0);

    printf("[PASS] test_hexToRgb\n");
}

void test_mapTimeToLEDIndices() {
    int h_idx, m_idx;
    
    // Test 12:00 -> Minute at x/2 (top), Hour at x/2 (top)
    mapTimeToLEDIndices(12, 0, 190, h_idx, m_idx);
    assert(h_idx == 95);
    assert(m_idx == 95);

    // Test 06:00 -> Hour at index 95 (12 o'clock), Minute at index 95 (12 o'clock)
    // Wait! In mapTimeToLEDIndices:
    // float hourFraction = ((hour - 6 + 12) % 12) + minute/60.0;
    // hourFraction for hour=6 is (6-6) = 0 -> Hour at index 0 (6 o'clock)! Correct!
    mapTimeToLEDIndices(6, 0, 190, h_idx, m_idx);
    assert(h_idx == 0);
    assert(m_idx == 95);

    printf("[PASS] test_mapTimeToLEDIndices\n");
}

void test_calculateCurrentBrightness() {
    ConfigSettings conf = {
        190, "#FF0000", "#00FF00", "#FFFFFF",
        1.0f, 0.1f, "internet", true,
        "", "", false, 23, 6,
        90.0f, false, "cw", 24.0f,
        51.5f, -0.1f, 0.0f
    };

    // Daylight (noon)
    float d_br = calculateCurrentBrightness(12, 0, conf);
    assert(d_br == 1.0f);

    // Night (3 AM)
    float n_br = calculateCurrentBrightness(3, 0, conf);
    assert(n_br == 0.1f);

    // Timer Schedule Enabled: Force Off window (23:30 / 11:30 PM)
    conf.timerScheduleEnabled = true;
    float scheduled_br = calculateCurrentBrightness(23, 30, conf);
    assert(scheduled_br == 0.0f);

    printf("[PASS] test_calculateCurrentBrightness\n");
}

int main() {
    printf("=== Running Native Embedded Engine C++ Assertions ===\n");
    test_hexToRgb();
    test_mapTimeToLEDIndices();
    test_calculateCurrentBrightness();
    printf("All Engine unit tests passed successfully!\n");
    return 0;
}