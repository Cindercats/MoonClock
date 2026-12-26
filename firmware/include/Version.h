#ifndef VERSION_H
#define VERSION_H

// The clock program's version. Change it here for each release: the web page
// shows it, tools/make_release.py puts it on the installer page, and
// tools/check_web.py checks it matches the number written in web/index.html.
#define MOONCLOCK_VERSION "0.24.6"

// 0 = the normal program.
// 1 = the TEST UPDATE: the same clock, but with a different start-up sequence (a green
//     snake running anticlockwise, then two green blinks) and "-test" after the version,
//     so you can see that a Wi-Fi update really installed. See TEST_UPDATE.md.
#define TEST_UPDATE_BUILD 0

#if TEST_UPDATE_BUILD
#define MOONCLOCK_BUILD_NAME MOONCLOCK_VERSION "-test"
#else
#define MOONCLOCK_BUILD_NAME MOONCLOCK_VERSION
#endif

#endif
