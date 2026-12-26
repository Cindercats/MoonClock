# Moon Clock

A ring of LEDs that shows the time and the moon. Two coloured hands tell the time, and an arc of light
grows and shrinks with the moon's phase, turned to match the side of the moon that is lit where you live.

It runs on a small ESP32-C3 board and is set up from a web page on your phone or computer.

**[Read the user booklet (PDF)](docs/Moon_Clock_Booklet.pdf)** for setting up and using the clock.

## What it does

- **Time** from the internet, with summer time handled for the location you choose.
- **Moon phase and angle**, from no light at new moon to the whole ring at full moon.
- **Brightness** that changes gently at dawn and dusk.
- **Effects**, each of which you can switch on or off: twinkling and shooting stars, full moon shimmer, sunrise and
  sunset glow, hourly chime (light only), rain and snow warnings, pagan festivals, blood moons, blue moons and
  supermoons.
- **Special dates**: Christmas, New Year and six of your own.
- **Countdown timer**, on and off hours, and your own colours.
- **Updates over Wi-Fi**, protected by a password.

If Wi-Fi drops out, the clock keeps running. It only needs a connection to find out the time after a restart.

## What you need

| Part | Notes |
|---|---|
| ESP32-C3 Super Mini | Other boards need changes to `platformio.ini` |
| WS2812B LED strip | 60 to 255 LEDs, joined in a ring |
| 5 V power supply | 4 A or more, or 5.5 A or more for over 198 LEDs |

## Wiring

- Strip **data in** to **GPIO 4** on the board.
- Strip **5 V** and **ground** to the power supply, using suitably thick wire.
- Power supply **ground** to the board's **ground** as well.

Do not connect the supply's 5 V to the board's 5 V pin while USB is plugged in.

The first LED goes at the **6 o'clock** position, and the strip runs **clockwise** as you look at the clock.

## Installing

You need [PlatformIO](https://platformio.org/), either in VS Code or on its own. Connect the board by USB, then run
this in the project folder:

```
pio run -t upload
```

After that, newer versions can be installed from the clock's own web page, using
[MoonClock-update.bin](docs/firmware/MoonClock-update.bin).

## First start

1. The clock makes its own Wi-Fi network, **MoonClock_Setup**. Join it and open `http://192.168.4.1`.
2. If your ring does not have 198 LEDs, set **LED Count** on the **Clock** tab and save.
3. On the **Wi-Fi** tab, enter your home network's name and password. The network must be 2.4 GHz.
4. The clock restarts, joins your network and shows the last number of its address in coloured lights. The booklet
   explains how to read it.
5. Open the clock's web page, set your **Location**, and set an **update password** on the **Wi-Fi** tab.

The web page is for your home network only. Apart from updates and factory reset, it does not ask for a password, so
do not make it reachable from the internet.

## Working on the code

[DEVELOPMENT.md](DEVELOPMENT.md) explains the layout, how to add settings and effects, and how to make a release. The
tests run on a computer, without a clock:

```
pio test -e native
```

## Licence

[MIT](LICENSE): you may use, change and share it, as long as you keep the licence notice.

## Thanks to

- [Open-Meteo](https://open-meteo.com/) for weather forecasts, time zones and town search
- The [US Naval Observatory](https://aa.usno.navy.mil/) for solstice and equinox times
- [FastLED](https://fastled.io/), [ESPAsyncWebServer](https://github.com/esphome/ESPAsyncWebServer) and
  [ArduinoJson](https://arduinojson.org/)
