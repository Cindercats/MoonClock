#include "EffectParts.h"

// Works out what every effect needs to know, once for each frame.
Frame::Frame(CRGB *leds, const CRGB *clock, const ConfigSettings &config, unsigned long now)
    : leds(leds), clock(clock), config(config), count(ringSize(config)), now(now) {
    when.known = getLocalTime(&when.local, 10);
    when.manual = config.useManualTime;

    // Dawn, dusk and the moon take a lot of sums and change slowly, so they are only worked
    // out again after a second, or when the minute changes
    static struct { int dayStart, nightStart; float brightness; bool night, fullMoon; } slow;
    static unsigned long slowTime = 0;
    static long slowMinute = -2;
    long minute = when.known ? minuteStamp(when.local) : -1;
    if (minute != slowMinute || now - slowTime >= 1000) {
        slowMinute = minute;
        slowTime = now;
        getDayNightTimes(config, slow.dayStart, slow.nightStart);
        slow.brightness = when.known ? brightnessAt(when.local.tm_hour * 60 + when.local.tm_min, slow.dayStart, slow.nightStart) : 0;
        slow.fullMoon = isFullMoon(config);

        // night follows the manual time if that is on
        int shown = config.useManualTime ? config.testHour * 60 + config.testMinute
                                         : when.local.tm_hour * 60 + when.local.tm_min;
        slow.night = (when.known || config.useManualTime) && !inWindow(shown, slow.dayStart, slow.nightStart) &&
                     brightnessAt(shown, slow.dayStart, slow.nightStart) > 0.0f;
    }
    dayStart = slow.dayStart;
    nightStart = slow.nightStart;
    when.brightness = slow.brightness;
    night = slow.night;
    fullMoon = slow.fullMoon;

    if (config.displayTime && (when.known || config.useManualTime)) {
        mapTimeToLEDIndices(config.useManualTime ? config.testHour : when.local.tm_hour,
                            config.useManualTime ? config.testMinute : when.local.tm_min,
                            count, hourLED, minuteLED);
    }
}

float Frame::brightnessAt(int minutes, int dayStart, int nightStart) const {
    return rampedBrightness(minutes, dayStart, nightStart, config.brightnessDay, config.brightnessNight);
}

float Frame::level(float least) const {
    return when.known ? max(least, when.brightness) : 1.0f;
}

void Frame::startFromClock() const {
    memcpy(leds, clock, NUM_LEDS * sizeof(CRGB));
}
