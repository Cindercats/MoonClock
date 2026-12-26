# Proving the Wi-Fi update works

The project contains a ready-made test update. It is the same clock program with a
different start-up sequence, so you can see for certain that the update installed.

|                    | Normal program (0.22.0)            | Test update (0.22.0-test)                         |
|--------------------|------------------------------------|---------------------------------------------------|
| At start-up        | a white snake runs clockwise       | a **green** snake runs **anticlockwise**, then two green blinks |
| "Program version"  | 0.22.0                             | 0.22.0-test                                       |

The switch is one line in `firmware/include/Version.h`: `#define TEST_UPDATE_BUILD 0` (normal) or `1` (test).

## Part 1: put the normal program on the clock by cable (once)

1. Make sure `platformio.ini` has the two lines from `platformio_additions.txt` items 3 and 4
   (`extra_scripts = pre:tools/pio_build_web.py` and `board_build.partitions = partitions_ota.csv`).
2. Check that `Version.h` says `#define TEST_UPDATE_BUILD 0`.
3. Plug the clock in by USB and upload as usual (the arrow button in VS Code, or `pio run -t upload`).
   This must be by cable, because it changes the memory layout.
4. The clock starts with the **white** snake. Open its web page, Wi-Fi tab, Firmware Update:
   it says "Program version: 0.22.0".
5. Open "Set the update password", enter a password (6 to 32 characters, no spaces) twice and press Save Password.

## Part 2: build the test update

1. In `firmware/include/Version.h` change `#define TEST_UPDATE_BUILD 0` to `#define TEST_UPDATE_BUILD 1` and save.
2. Build only, do not upload:
   - VS Code: click the **tick** (Build) button at the bottom, or
   - Terminal in the project folder: `pio run`
   Wait for `SUCCESS`. The last lines show the program size (about 1 MB is normal).

## Part 3: find the file

The update file is **`firmware.bin`**, in this folder inside your project:

    <your project folder>\.pio\build\esp32c3_supermini\firmware.bin

(The last folder is named after the environment in `platformio.ini`, the name in `[env:...]`.)

- `.pio` is a hidden folder. In Windows Explorer choose View, Show, Hidden items. Or open the folder directly:
  in the terminal, in the project folder, run `explorer .pio\build\esp32c3_supermini`.
- Several .bin files are there. Use only **firmware.bin**. Not `bootloader.bin`, not `partitions.bin`, not `firmware.elf`.
- To use it from an Android phone, copy it somewhere the phone can reach (email it to yourself, put it in a cloud
  drive, or copy it over USB) and save it in the phone's Downloads folder. Rename it `MoonClock-test.bin` if you like.

## Part 4: install it over Wi-Fi

1. On the phone or PC, open the clock's web page and go to the Wi-Fi tab, Firmware Update.
2. Press Choose File and pick `firmware.bin`.
3. Enter the update password and press **Install Update**.
4. A bar shows the progress. After the upload the page says "Installed. The clock is restarting...".
5. Watch the ring: you should see the **green snake running anticlockwise, then two green blinks**.
6. The page reloads by itself and now says "Program version: 0.22.0-test". Your settings are unchanged.

That proves the update worked. To go back, set `TEST_UPDATE_BUILD` to `0`, build again and
install the new `firmware.bin` the same way: the white snake returns.

## If something goes wrong

| What you see | Meaning |
|--------------|---------|
| "No update password is set yet" | Do step 5 of Part 1. |
| "Wrong password" | Five wrong tries lock the update for a minute. |
| "That looks like the full installer file" | You chose `bootloader.bin` or a merged file. Use `firmware.bin`. |
| "That firmware is for a different board" | The file was built for another chip. |
| The upload finishes but the old start-up appears | The file was not rebuilt after the `Version.h` change. Build again and check the page says 0.22.0-test. |
| The page cannot reach the clock after the update | Wait a minute and reload. If the ring stays dark, install by cable with the USB installer or `pio run -t upload`. |
| `pio run` fails, program too big | Tell me the message; the program slot holds 1.9 MB. |

Remember to set `TEST_UPDATE_BUILD` back to `0` before making a real release
(`tools/make_release.py` refuses to run while it is 1).
