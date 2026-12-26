#ifndef EFFECT_IDS_H
#define EFFECT_IDS_H

// The effects that can be switched on and off, saved as bits in ConfigSettings::effectFlags.
// Never change these numbers. The gaps were once used for tests, and are free.
#define EFFECT_STARS 1
#define EFFECT_SHOOTING 2
#define EFFECT_CHIME 4
#define EFFECT_GLOW 8
#define EFFECT_FULLMOON 16
#define EFFECT_DATES 64       // also Christmas and New Year
#define EFFECT_RAIN 512
#define EFFECT_PAGAN 2048
#define EFFECT_SNOW 8192

#endif
