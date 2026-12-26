#ifndef EFFECT_IDS_H
#define EFFECT_IDS_H

// The effects that can be switched on and off are saved as bits in
// ConfigSettings::effectFlags. The other numbers are only used to ask for a
// test or to start a celebration, and are never saved.
#define EFFECT_STARS 1
#define EFFECT_SHOOTING 2
#define EFFECT_CHIME 4
#define EFFECT_GLOW 8
#define EFFECT_FULLMOON 16
#define EFFECT_TIMER 32       // test only
#define EFFECT_DATES 64
#define EFFECT_XMAS 128       // test only
#define EFFECT_NEWYEAR 256    // test only
#define EFFECT_RAIN 512
#define EFFECT_BIRTHDAY 1024  // deliberately not on the web page
#define EFFECT_PAGAN 2048     // the pagan days: switch on and off, and the show that plays
#define EFFECT_PAGAN_TEST 4096  // test only: add a PaganKind number (4096 to 4106)

#define EFFECT_SNOW 8192      // snow warning: switch on and off, and the show that plays

#endif
