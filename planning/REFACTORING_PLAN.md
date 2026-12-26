# Code review and refactoring plan

Reviewed on 26 December 2026 at version 0.24.2: the firmware, web page, tools and tests. The
findings come from reading the code, plus compiler warnings and a few calculations. None has been reproduced on a clock.

**Progress:** all seven steps are done. In step 1, S1, S4, S5, S6 and the factory reset part of S3 are fixed. They were checked on a computer
with stand-ins for the hardware, comparing the old and new code. Version 0.24.5 (steps 1 to 4) has been installed on a clock and appears to work correctly. Steps 5 (0.24.6), 6 (0.24.7) and 7 (0.24.8) have not been on a clock yet.

## Overall

The base is sound. Settings are described once in a table, the maths is separate from the
hardware and has 103 tests, and the compiler's standard warnings are clean for that part.
The weak spots are where the web server and the drawing code meet, and the effects, which
each repeat the same checks in slightly different ways.

## Findings: stability

| # | Importance | Problem | Where |
|---|---|---|---|
| S1 | High | **A timer started too early blocks the clock.** If a timer is started before the first drawing (while the IP number is showing, or before the time is known), the clock waits for the timer and the timer waits for the clock. The ring stays blank until the timer is cancelled. | `main.cpp` (`ringBusy`, `lastRender`), `EffectTimer.cpp` |
| S2 | High | **Settings are changed while they are being used.** The web server runs in its own task and writes straight into the `config` that the drawing code is reading. A save can be seen half-finished: a wrong colour, time or date for a moment. | `Network.cpp` `/update`, used everywhere |
| S3 | High | **Anyone on the home network can reset the clock**, change its settings or switch it off. `/reset` needs no password and no particular content, so a web page open on a phone at home may be able to trigger it too. | `Network.cpp` |
| S4 | Medium | **A second upload cancels an update in progress.** The upload flags are cleared before checking whether one is already running, and before checking the password. The old program is kept, so the clock is not damaged. | `FirmwareUpdate.cpp` `onUpload` |
| S5 | Medium | **Fireworks write outside the LED array** if LED Count is below 18. The lowest index was -8 with 10 LEDs. The Imbolc effect also divides by zero below 6 LEDs. The normal 198 is safe. | `EffectShows.cpp` `drawNewYear`, `EffectPagan.cpp` |
| S6 | Low | **An effect can skip a day.** Chime, dates and rain remember the last time they played as an hour or minute, without the date. If only one play is possible each day, the next day's looks like a repeat. | `checkChime`, `checkDates`, `checkRain` |
| S7 | Low | **The loop stops for over a second each minute** while the hands sweep, because it uses `delay`. Power, Wi-Fi and restart requests wait. | `ClockRender.cpp` `fadeTo` |
| S9 | Medium | **Effects are sized for 198 LEDs.** The moon's soft ends (35 LEDs), the chime comet's tail (30) and the shooting star (40 to 75) are fixed lengths, so they fill too much of a small ring. | `Engine.cpp`, `EffectChime.cpp`, star effects |
| S8 | Low | **The moon arc still uses the average month**, which can be more than half a day out. Full Moon Shimmer now uses the real time, so the two can disagree. | `calculateMoonPhase` |

## Findings: reuse

| # | Repetition | Count |
|---|---|---|
| R1 | Reading the local time, each with its own failure check | 19 places |
| R2 | "May this effect play now?" (manual time, chime hours, brightness, already played) | 4 versions, each slightly different |
| R3 | Working out where the hands are, to leave them visible | 4 effects |
| R4 | Copying the clock frame, drawing, then showing it | 8 copies, 18 calls to `FastLED.show` |
| R5 | Limiting LED Count to a safe range | 4 places, and some code does not |
| R6 | Every setting named separately for loading and saving in `app.js` | about 40 names, twice |
| R7 | Web page test names matched to effects in one long chain | `Network.cpp` `/demo` |

## Findings: readability

- **R8** (done) 102 `CHANGED:` comments describe old edits rather than the code. Git already records those.
- **R9** `updateEffects` is one 165-line function handling tests, priorities, timing and drawing.
- **R10** `EffectShows.cpp` holds five unrelated effects.
- **R11** Settings, colours, positions and the loop share data through `extern` variables in several files.
- **R12** (done) Out-of-date files: `User_Manual.txt` gives the wrong data pin (8, the code uses 4) and a reset method that does
  not exist. `platformio_additions.txt`, `wokwi.toml`, `memory/`, `scripts/` and most of
  `DICTIONARY.md` describe the first version. The simulator
  was also out of date and has been removed.
- **R13** (done) `DEVELOPMENT.md` says the settings tests were removed. They are present and pass.

## The plan

Each step leaves a working clock and is its own commit. Bugs are fixed before anything is rearranged,
so a later problem can be traced to one kind of change.

### Step 1: fix the faults (done)
- S1: let the first drawing happen even when a timer is waiting.
- S4: check "already running" and the password before touching any upload flag.
- S5: raise the lowest LED Count and make every ring position wrap safely through one function.
- S6: include the date in "already played".
- Keep the IP number centred on rings of any size, not just 198.
- S3 (part): factory reset needs the update password.
- Tests added for the shared ring position and "already played" functions.

### Step 2: tidy (done, no change in behaviour)
- Remove the `CHANGED:` labels, keeping any explanation that is still useful (R8). `LegacyConfig.h` keeps its labels, because it must not be edited.
- Delete the out-of-date files, mark the first version's planning documents as history, and correct `DEVELOPMENT.md` (R12, R13).
- Run the tests, the build and `check_web.py` automatically on GitHub for every push.

### Step 3: one owner for the settings (done: S2 and the shared variables in R11)
- The web server leaves changes in an inbox with a lock; the main loop collects them between frames. This replaced the
  queue first planned, because the page reads its settings back straight after a save and must see the new ones.
- The main loop is then the only code that changes `config`, so no half-finished save can be drawn.
- Timer, power, test, restart and reset requests use the same inbox instead of separate shared variables.
- Also fixed: a save made in the last second before a restart is kept, and a timer cancelled while the clock is off no
  longer shows time left.
- The solstice and equinox dates fetched from the internet are still shared without a lock (`Pagan.cpp`).

### Step 4: a shared toolkit for effects (done: R1 to R5 for the effects, and S9)
- `Frame`: worked out once per frame and passed to every effect. It holds the local time, brightness, night,
  LED count and hand positions.
- `Schedule`: one tested answer to "may this play now?", used by the chime, dates, rain and pagan days.
- `Ring`: safe positions, lengths given as a share of the ring so effects suit any size (S9), and drawing over the clock
  while leaving the hands visible. At 198 LEDs the picture must not change.
- Scaled to the ring: the moon's soft ends, the chime comet, shooting stars and fireworks. Patterns such as the Christmas
  blocks and rain waves keep their size, so a small ring shows fewer of them.
- Checked by recording 62 scenes at 60, 120, 198 and 255 LEDs before and after. Apart from the scaling, two things
  differ: effects tested while manual time is on now leave the displayed hands visible instead of the real time's, and
  nightfall is noticed up to a second sooner.

### Step 5: make every effect the same shape (done: R7, R9, R10 and the rest of R4)
- Each effect gets the same small set of functions: is it due, start, draw, stop.
- One table lists the effects in priority order with their web test names. `updateEffects` becomes a short loop over it.
- `EffectShows.cpp` is split into dates and Christmas, New Year, rain and snow, and birthday.
- Only one place calls `FastLED.show` for the effects.
- `check_web.py` checks that every test button names an effect.
- Checked by recording 72 scenes at 60, 120, 198 and 255 LEDs before and after. All match except when a test or timer
  interrupts at night: stars already showing are now cleared, the next shooting star keeps its time after a test, and
  the clock returns one frame (0.03 seconds) later after an effect.
- Also different: an unknown test name is refused instead of showing stars, and a show no longer cuts into a chime.

### Step 6: web page and access (done: R6, and S3 as decided below)
- `app.js` loads and saves from one list of settings. Each control's id is the setting's name.
- `check_web.py` and `test_settings` fail if a setting is missing from the list or has no control.
- Also fixed: saving when the page could not load the settings sent blank boxes, which switched the effects off and
  turned the colours black. The page now refuses to save until the settings have loaded.
- Checked by running the old and new pages in Chrome with a stand-in for the clock. Apart from that fix, they showed and
  sent the same in every case.
- Settings changes and power stay without a password.

### Step 7: smoother drawing (done: S7, S8)
- The hands move a little each time round the main loop, instead of the loop waiting for them. The sweep looks the same
  and takes the same time (1.8 seconds), but the longest wait fell from about 1.8 seconds to about 0.02.
- The moon arc runs between the real new and full moon times, which agree with astronomy software to within a minute up to
  2050. The average month was up to 18 hours out, or 10 LEDs on a ring of 198.
- Also fixed: after choosing a smaller LED Count, the LEDs past the new end stayed lit.
- Checked by running the whole main loop, old and new, on a computer with a stand-in for the ring. With the same moon,
  the settled pictures are identical at 60, 120, 198 and 255 LEDs.

## Checking each step

- Before step 4, record the ring's output for a set of fixed times and effects on a computer. After each
  move, the output must be identical.
- After every step: all tests, the firmware build, `check_web.py`, and the program size.
- On the clock after steps 1, 3, 5 and 7: a normal minute change, one of each effect, a timer, a settings save during an
  effect, and a Wi-Fi dropout.

## Not worth changing

- The settings table, the pagan date table, the update file checks and the Wi-Fi status logic are clear and tested.
- `LegacyConfig.h` must stay exactly as it is, so that old clocks can still be updated.

## Decisions made

- Factory reset needs the update password. A forgotten password is cleared by a USB install with **Erase device** ticked.
- The simulator is no longer used and has been removed.
- Clocks are built in different sizes, so LED Count stays on the page. Clocks have 60 to 255 LEDs.
- Settings changes and the power button do not ask for a password, so anyone on the home network can use them.
