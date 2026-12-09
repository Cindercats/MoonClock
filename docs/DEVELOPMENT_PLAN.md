# Moon Clock - Development Plan

## Project Overview
The Moon Clock is an ESP32-based smart clock driving an addressable WS2812B/WS2811 LED strip arranged in a circle. It displays:
1. **Time**: Single LED for Hour, single LED for Minute (configurable colors).
2. **Moon Phase**: An expanding/contracting arc of LEDs showing the current moon phase (New Moon = 0 LEDs, Full Moon = all LEDs).
3. **Brightness Control**: Automatic dimming during nighttime/dusk, daylight full brightness (both configurable via web interface).
4. **Web Configuration Interface**: Hosted directly on the ESP32 (and in the GUI simulator) for setting colors, brightness levels, timezone/NTP settings, location (lat/lon for sunrise/sunset or auto-dusk), and LED count (`x`).
5. **On-Screen Simulator**: Interactive HTML5/JS graphical simulator mimicking the physical LED ring and web controls prior to ESP32 firmware deployment.

---

## Development Phases

### Phase 1: Architecture, Data Dictionary & Folder Setup [COMPLETED]
- Establish directory layout and project governance.
- Define `docs/DICTIONARY.md` containing all variables, functions, data structures, and configuration properties.
- Establish test harness requirements and development rules.

### Phase 2: Core Algorithm & Mathematical Library [COMPLETED]
- **LED Index Mapping**: Verified 6 o'clock index 0 mapping.
- **Moon Phase Calculation**: Implemented UK-oriented arc expansion.
- **Dusk/Daylight Brightness Interpolation**: Logic verified.

### Phase 3: Interactive Graphical Web Simulator [COMPLETED]
- Build HTML5 Canvas visualizer rendering an $x$-LED ring.
- Implement simulation engine sharing identical math/logic.
- Integrated Web GUI mock for color pickers and brightness sliders.

### Phase 4: ESP32 Firmware Architecture [IN PROGRESS]
- Setup PlatformIO / C++ project structure.
- **Hardware Abstraction Layer (HAL)**: FastLED or Adafruit NeoPixel integration.
- **NTP & Time Management**: Sync time using standard ESP32 `configTime` or `NTPClient`.
- **Web Server & Config Storage**: AsyncWebServer + Preferences / LittleFS to store and serve configuration.
- **LED Render Engine**: Layer blending engine (Moon phase background layer + Minute layer + Hour layer).

### Phase 5: Hardware Integration & Verification
- Compile and flash to ESP32.
- Verify WS2812B/WS2811 signal timing, LED count flexibility ($x$), power consumption safety.
- Test web interface connectivity and persistent storage.

### Phase 6: Refactoring, Testing & Documentation Finalization
- Final code review against `docs/DICTIONARY.md`.
- Run full test suite.
- Comprehensive inline comment review.

---

## Refactoring & Maintenance Guidelines
- Every new function or variable MUST be registered in `docs/DICTIONARY.md` before implementation.
- Unit tests must be updated/added for any modified logic.
- Modular component structure must be preserved (Math/Logic -> HAL -> Web/UI).
- Final code review against `docs/DICTIONARY.md`.
- Run full test suite.
- Comprehensive inline comment review.

---

## Refactoring & Maintenance Guidelines
- Every new function or variable MUST be registered in `docs/DICTIONARY.md` before implementation.
- Unit tests must be updated/added for any modified logic.
- Modular component structure must be preserved (Math/Logic -> HAL -> Web/UI).