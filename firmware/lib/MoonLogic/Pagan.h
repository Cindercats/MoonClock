#ifndef PAGAN_H
#define PAGAN_H

#include <stdint.h>
#include <stddef.h>

// The days the pagan effects mark: the eight festivals of the Wheel of the Year,
// total lunar eclipses ("blood moons"), blue moons and supermoons.
enum PaganKind {
    PAGAN_SAMHAIN = 0,    // 31 October
    PAGAN_YULE,           // winter solstice (21 or 22 December)
    PAGAN_IMBOLC,         // 1 February
    PAGAN_OSTARA,         // spring equinox
    PAGAN_BELTANE,        // 1 May
    PAGAN_LITHA,          // summer solstice
    PAGAN_LUGHNASADH,     // 1 August
    PAGAN_MABON,          // autumn equinox
    PAGAN_BLOOD,          // total lunar eclipse
    PAGAN_BLUE,           // the second full moon in a calendar month
    PAGAN_SUPER,          // a full moon at its closest to the Earth
    PAGAN_KIND_COUNT
};

// One dated event. Times are UTC.
struct PaganEvent {
    int16_t year;
    uint8_t month, day, hour, minute;
    uint8_t kind;  // PaganKind
};

// Worked out in advance (PaganTable.cpp, made by tools/gen_pagan_table.py)
extern const PaganEvent kPaganTable[];
extern const int kPaganTableCount;
extern const int kPaganFirstYear, kPaganLastYear;

const char *paganName(int kind);

// The pagan day listed for a local date. tzOffsetMinutes is the local time zone, minutes
// east of UTC. Returns -1 when there is none. A moon event is listed on the date its night
// begins: a full moon at 05:00 on the 24th belongs to the night of the 23rd.
// Several can fall on one day: a blood moon wins, then a blue moon, then a festival,
// then a supermoon.
int paganToday(int year, int month, int day, int tzOffsetMinutes);

// The moon event whose night (noon to noon) includes this local time, or -1.
int paganMoonNight(int year, int month, int day, int minuteOfDay, int tzOffsetMinutes);

// What to show at this local time, or -1. Moon events need night (dusk to dawn), and last
// the whole night. Festivals need festivalHours, and go by the calendar date.
int paganNow(int year, int month, int day, int minuteOfDay, int tzOffsetMinutes, bool night, bool festivalHours);

// The next pagan day on or after the given local date
bool paganNext(int year, int month, int day, int tzOffsetMinutes,
               int &kind, int &outYear, int &outMonth, int &outDay, int &daysAway);

// --- Dates collected from the internet -------------------------------------------------
// The solstices and equinoxes are fetched once a year. A fetched time is only kept if
// it agrees with the built-in one to within a day, so a wrong reply can do no harm.
// Returns how many of the four were kept.
int paganParseSeasonsJson(const char *json, int year);
bool paganHaveFetched(int year);  // true if this year's dates came from the internet

// The solstice or equinox for a year (kind is YULE, OSTARA, LITHA or MABON), taken from
// the internet if fetched, else the table, else worked out. Times are UTC.
bool paganSeason(int year, int kind, int &month, int &day, int &hour, int &minute);

// Mean solstice or equinox worked out by formula, for years outside the table
bool paganSeasonEstimate(int year, int kind, int &month, int &day, int &hour, int &minute);

// For tests
void paganClearFetched();

#endif
