# Moon Clock: developer notes

## Layout

| Folder | What is in it |
|---|---|
| `firmware/lib/MoonLogic/` | Code with **no Arduino parts**: settings, moon and sun maths, time helpers, and `Engine` (which works out each LED's colour). It can be tested on a computer. |
| `firmware/src/` | The clock itself: `main.cpp` (start-up and the main loop), `ClockRender.cpp` (works out the clock picture and fades), `Power.cpp` (operating hours and the on/off button), `Timezone.cpp`, `StatusLight.cpp` (start-up lights, Wi-Fi status, IP number), `Effects.cpp` (the list of effects in order of importance, and which one is shown), `EffectFrame.cpp` (what every effect needs to know, worked out once a frame), one `Effect<Name>.cpp` file for each effect (`EffectTimer`, `EffectNewYear`, `EffectBirthday`, `EffectChime`, `EffectFullMoon`, `EffectGlow`, `EffectPagan` for the pagan days) or closely related pair (`EffectDates` for your own dates and Christmas, `EffectRain` for rain and snow, `EffectStars` for stars and shooting stars), `PaganDates.cpp` (collects solstice and equinox dates from the internet), `Network.cpp` (Wi-Fi and the web server), `Weather.cpp`. |
| `firmware/include/` | Headers for `src`, `PrefsStore.h` (saves settings in flash) and `WebInterface.h`, which is **made automatically from `web/` - do not edit it**. |
| `web/` | The control page: `index.html` (layout and text), `style.css` (look), `app.js` (what the buttons do). You can open `index.html` in a browser to see the layout. |
| `tools/` | `gen_pagan_table.py` (works out the pagan dates, needs `pip install astronomy-engine`), `build_web.py` (turns `web/` into `WebInterface.h` before each build), `check_web.py` (checks the page against the settings table and the list of effects), `pio_hide_paths.py` (keeps this computer's folder names out of the program), `make_release.py` (makes the installer files, see below), `booklet/` (the source of the user booklet). |
| `docs/` | What people download: the installer page, the firmware files and the user booklet. |
| `planning/` | `REFACTORING_PLAN.md` is current. The other documents describe the first version and are kept as history. |
| `firmware/test/` | Tests that run on a computer. **Each test goes in its own folder** named `test_something`, with a `test_main.cpp` inside. A `.cpp` file sitting directly in `firmware/test` is added to *every* test and will break them. |

## Running the tests

`pio test -e native`

This needs a C++ compiler on your computer (on Windows, MinGW). It does not need the board.
Run the tests before every upload:

| Tests | What they check |
|---|---|
| `test_logic` | Moon and sun maths, the brightness ramp, time helpers, hand positions, drawing the ring, Wi-Fi status and the snow chance |
| `test_engine` | The whole picture for a given time and moon |
| `test_settings` | Saving, loading, limits, and moving settings from old versions |
| `test_inbox` | Settings and requests passing from the web server to the main loop |
| `test_pagan` | The pagan dates, time zones and moon nights |
| `test_update` | Which update files are accepted, and the password lock |

GitHub also runs the tests, `check_web.py` and the firmware build after every push
(`.github/workflows/checks.yml`). The results are on the repository's Actions tab.

## Two things at once: the web server and the main loop

The web server and the weather lookup run at the same time as the main loop. They must not touch the clock's variables.
Everything passes through one `Inbox` (`lib/MoonLogic/Inbox.h`, made in `main.cpp`, included with `ClockInbox.h`):

- **Reading settings** outside the main loop: `inbox.settings()` gives a complete copy, including the newest save.
- **Changing settings:** `inbox.changeSettings(...)`. Only `collectInbox` in `main.cpp` changes `config`, between frames.
  It also saves the settings to flash and redraws.
- **Asking for something:** `inbox.ask(ASK_TIMER, seconds)`, and the same for power, tests, restart and reset. To add a
  request, add it to the `Request` list and handle it in `collectInbox`.
- **Telling the web page something:** add it to `ClockStatus`, which the main loop publishes.

The main loop's own code (drawing, effects, power) can read `config` directly.

## Adding a setting

1. Add the field to `ConfigSettings` in `Config.h`.
2. Add **one line** to the table at the top of `Settings.cpp`: the name the web page uses, the
   key it is saved under (15 characters at most), its type, limits and default.
   For a tick box that switches an effect on and off, add an `EFFECT_` number in `EffectIds.h`
   and a `KIND_FLAG` line instead.
3. Add the control to `web/index.html`, with the setting's name as its `id`, and add the name to `SETTINGS` in
   `web/app.js`. The type of control decides how the value is shown and read: a tick box, a `time` box (kept as minutes
   after midnight), a colour, a list of whole numbers, or a number. A number that may have decimals needs a `step`, such as `step="0.01"`.
4. Run `python tools/check_web.py`. It fails if the table, the list and the controls do not match.

Saving, loading, limits, defaults and the web page's data all follow from that one line.

## Settings storage

Each setting is saved under its own key, so adding a setting never disturbs the others.
Earlier versions saved everything as one block under the key `config`. `LegacyConfig.h` describes
that old layout so it can be read once; the settings are then saved under their own keys and the
block is deleted. **Never edit `LegacyConfig.h`.**

Once a clock has started on this version, going back to an older version will lose its
settings, because the old code only looks for the block that has been removed.

## Helpers worth knowing

- `inWindow(value, from, to)` and `inHoursInclusive(hour, from, to)` for time ranges that may wrap midnight
- `Ring.h`: `ringIndex(position, count)` for any LED position worked out by adding or subtracting, so it cannot leave the
  ring, and `ringLength(length, count)` for lengths. Choose lengths for a ring of 198 LEDs; this gives the same share of
  any other ring.
- `Schedule.h`: `schedule.due(...)` says whether an effect may play by itself now. It covers manual time, the hours, the
  brightness, and having already played this minute.
- `rampedBrightness(...)`, `civilTwilight(...)`, `newMoonTime(...)`, `fullMoonTime(...)`, `calculateMoonPhase(...)`,
  `getLiveMoonAngle(...)` in `Astro.h`. The phase runs evenly between the real new and full moons.

## Changing the picture

Nothing in the main loop should wait, so do not use `delay` there. `startClockChange` (`ClockRender.cpp`) begins a change
to the current time, and `updateClock` takes one small step each time round the loop: a sweep of the hands when a
minute passes, or a single fade. `clockFrame` always holds the clock as it is at that moment, and the effects are drawn on top.
`updateClock` also moves the second hand, which is put on last so that the picture beneath it need not be worked out again.


## When Wi-Fi drops out

Wi-Fi is needed to find out the time, not to keep it. Once the clock has been drawn, `WifiStatus.h` (tested in
`test_logic`) keeps it running through a dropout, and only shows the IP number again if it has changed. `StatusLight.cpp`
retries the connection every minute, and `Weather.cpp` drops a forecast after an hour offline. A clock restarted with
no Wi-Fi still has to wait, because it has no way to know the time.

## Adding an effect

Every effect is given a `Frame` (`EffectParts.h`) with the ring to draw on, the clock's own picture, the settings, the
time, the brightness and where the hands are. Use these instead of working them out again:

- `f.startFromClock()` to draw on top of the clock, and `f.onHand(i)` to leave the hands visible
- `f.count` for the number of LEDs, and `f.now` for the time in milliseconds
- `f.when` with a `Schedule` to decide when to play
- `f.level(least)` for a brightness that follows the clock

Every effect has the same shape, an `Effect` (`EffectParts.h`):

| Part | What it does |
|---|---|
| `name` | The name its test button sends, as in `testEffect('rain')`. A number after it is passed on as `play.option` (`pagan3`). |
| `role` | `ROLE_URGENT` interrupts anything (the timer). `ROLE_SHOW` waits its turn and holds the clock's picture still. `ROLE_GUEST` waits its turn while the clock keeps moving (the chime). `ROLE_LAYER` is drawn over the clock with other layers, for as long as it is due (stars, glow). |
| `due` | Should it play by itself now? |
| `start` | Sets `play.length`, and records the play in its `Schedule` unless it is a test. A layer only needs this to prepare a test. |
| `draw` | Draws one frame. Returning false ends it early. |
| `stop` | Forgets anything still moving. `nullptr` if there is nothing. |

1. Write `EffectName.cpp` with `#include "EffectParts.h"`, ending with its `const Effect nameEffect = { ... };`.
2. Declare it in `EffectParts.h`.
3. Add it to the list in `Effects.cpp`. Effects nearer the top go first; layers lower down are drawn on top.
4. If it can be switched on and off, add an `EFFECT_` number and a setting (see "Adding a setting"). For a test button, add
   `testEffect('name')` to the web page. `check_web.py` fails if no effect has that name.

Do not call `FastLED.show()` in an effect. `updateEffects` does it once a frame.

## The pagan days

- `Pagan.cpp` (in `lib/MoonLogic`) says which day it is and when the next one is. The festivals on fixed
  dates (Samhain 31 Oct, Imbolc 1 Feb, Beltane 1 May, Lughnasadh 1 Aug) are in the code. The solstices and
  equinoxes, blood moons (total lunar eclipses), blue moons and supermoons come from `PaganTable.cpp`.
- `PaganTable.cpp` is **made by `tools/gen_pagan_table.py`** and covers 2026 to 2045. Run the tool again
  (`python tools/gen_pagan_table.py 2026 2065`) before 2045. The solstices and equinoxes still work after
  the table ends, using a formula; the moon events do not.
- `PaganDates.cpp` fetches the solstice and equinox times from the US Naval Observatory once a week. A fetched
  time is only used if it is within a day of the built-in one. The web page shows "Dates: internet" or
  "Dates: built-in" so you can see which was used.
- A moon event belongs to one whole night, dusk to dawn, listed under the date of its evening. Before noon it is
  the night just ending, from noon on the night to come: 05:00 on the 24th is the night of the 23rd, and 21:00 on
  the 24th is the night of the 24th. Festivals go by the calendar date. `paganNow` decides what to show.
- Full Moon Shimmer follows the same one-night rule (`isFullMoonNight` in `Astro.cpp`), for every full moon.
- A supermoon here means a full moon within 361,400 km of the Earth.
- Pictures are in `EffectPagan.cpp`, one `case` for each day.
- Tests: `test_pagan` (the dates, the time zone handling and the internet reply checks).

## Updating the clock without development tools

Two ways, both made from the same build:

- **USB installer page** (Windows, Mac, Chromebook, and Chrome on Android with an OTG cable). A web page with an Install button (ESP Web Tools) writes the firmware through the browser. Used for a first install and for rescue. It keeps the settings, as long as "Erase device" is left unticked: the program is written in four pieces that leave out the settings area (nvs), and `make_release.py` stops if a piece would touch it. `MoonClock-full.bin` is one file covering everything, so writing that by hand does erase them.
- **Wi-Fi update.** The clock's own page (Wi-Fi tab, "Firmware Update") takes `MoonClock-update.bin`, checks the update password, writes it to the spare program slot and restarts. Settings are kept.

How it works in the code:
- `firmware/src/FirmwareUpdate.cpp`: `POST /firmware` (the file; password in the `X-Update-Password` header) and `POST /updatepw`. The password is saved in flash under the key `updPw` (a factory reset removes it, and needs it: `requireUpdatePassword`). With no password set, updates are refused. Five wrong passwords lock it out for a minute.
- `firmware/lib/MoonLogic/UpdateCheck.cpp` (tested by `test_update`): refuses files that are not an ESP32-C3 application image, so the full installer file and files for other chips are turned away before anything is written.
- `partitions_ota.csv`: two 1.875 MB program slots. `tools/make_release.py` stops if the program no longer fits.
- Nothing can brick the clock through the update: the new program is only used once the whole file has been received and checked. A program that is valid but misbehaves needs the USB installer to replace it.

### Making a release

1. Change the version in `firmware/include/Version.h` and the text "Version x.y.z" in `web/index.html` (`python tools/check_web.py` checks they agree).
   Change `VERSION` in `tools/booklet/booklet.html` too, then print that page to `docs/Moon_Clock_Booklet.pdf` from Chrome.
2. `pio run` (builds the program; the web page is rebuilt first).
3. `python tools/make_release.py` writes the `docs/` folder: the installer page, `manifest.json`, and the files in `firmware/`.
4. Publish `docs/` (below). Tell people the page address. For a clock that is already running, they download `MoonClock-update.bin` from that page and use the clock's Firmware Update card.

### Publishing with GitHub Pages (once)

1. Make a GitHub repository (public; Pages on free accounts needs this) and push the project, including the `docs/` folder.
2. In the repository: Settings, Pages, "Deploy from a branch", branch `main`, folder `/docs`.
3. The page is at `https://YOUR-NAME.github.io/REPOSITORY-NAME/`. After each release, commit and push the new `docs/` folder.

The firmware contains no passwords or Wi-Fi details (those are saved on each clock), but anyone with the link can download it.


## The snow warning

- `Weather.cpp` asks Open-Meteo for `precipitation_probability`, `snowfall` and `weather_code` for the next 3 hours. `highestSnowChance` (`lib/MoonLogic/Precip.cpp`, tested in `test_logic`) takes the highest chance among the hours forecast to have snow. 0 means a forecast with no snow, -1 means no forecast yet.
- `EffectRain.cpp` plays the snow show instead of the rain ripple when snow is ticked and `snowChance() >= snowThreshold`, because snow comes first in the list of effects. They share the repeat time and length (`rainEveryMinutes`, `rainSeconds`).
- Test button: `/demo?effect=snow`.
