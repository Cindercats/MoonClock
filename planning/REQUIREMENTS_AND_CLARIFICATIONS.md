> **Kept as history.** This describes the first version of the project. For how it works now, see `DEVELOPMENT.md`.

# System Requirements, Assumptions, and Clarifications

This document reviews the project specifications, documents key assumptions made for design purposes, and lists resolved parameters.

---

## 1. Requirement Traceability Matrix

| Requirement | Implementation Strategy | Status |
| :--- | :--- | :--- |
| **x** lights starting at 6 position and running clockwise. | Custom mathematical mapping formulas implemented in JS Simulator and C++ Firmware. | Plan Created |
| Colors configurable through web interface. | Simulated in HTML Web UI; persistent LittleFS/Preferences Web GUI on ESP32. | Plan Created |
| Time and moon phase achieved through Internet connection. | Simulated using JS Date & Moon-age equations; implemented via NTP and automated lunar calculations on ESP32. | Plan Created |
| Three lights show hour. Bright centre light, dimmed lights either side. | Overrides background moon phase; fallback behavior implemented when overlap occurs. | Plan Created |
| Three lights show hour. Bright centre light, dimmed lights either side. | Overrides background moon phase; fallback behavior implemented when overlap occurs. | Plan Created |
| Moon phase shown via expanding/contracting white arc across circumference. | Dynamic arc of configurable size ($0$ to $x$ lights) rendered beneath hands with faded boundary transitions. | Plan Created |
| Full brightness during daylight, auto-dimming to minimal at dusk. | Linear brightness transition calculated continuously based on configurable static times or dynamic local internet clock sunrise/sunset. | Plan Created |
| Developed for ESP32 and WS2812B/WS2811. | PlatformIO C++ codebase with FastLED library and AsyncWebServer. | Plan Created |
| Interactive graphical representation on screen first. | Self-contained, beautiful, responsive HTML5 Canvas and CSS Simulator. | Plan Created |
| Fully documented and testable (test harness). | Detailed dictionary, development plan, JS Unit test spec, and native ESP32 test files. | Plan Created |

---

## 2. Key Design & Technical Specifications (Updated per Clarifications)

1. **Physical Ring Layout**:
   - **Size**: Approximately 198 LEDs (configured as default, dynamically adjustable).
   - Starts index `0` at **6 o'clock** (bottom).
   - Clockwise direction:
     - 6 o'clock = index `x` (198)
     - 9 o'clock = index `x / 4` (50)
     - 12 o'clock = index `x / 2` (99)
     - 3 o'clock = index `3 * x / 4` (148)

2. **Moon Phase Arc Render Strategy**:
   - **Sizing**: At 50% moon phase, the arc covers roughly half of the LEDs.
   - **Fade Ends**: Instead of a hard boundary, the intensity of LEDs at both ends of the illuminated moon arc will softly fade to 0.
   - **Orientation**: Configurable via an offset angle (0° = 12 o'clock) or calculated automatically to represent Northern Hemisphere (UK) visual moon tilting (waxing starts from the right side).
   
3. **Hand Overlap and Multi-layer Render Order**:
   - **Layer 0 (Background)**: Moon phase arc (white or configurable color, faded edges).
   - **Layer 1 (Overlays)**: Hour and Minute indicators.
   - **Hour/Minute Conflict Override**: Hour and minute hand colors override the moon arc.
   - **Overlap Condition**:
     - If the minute hand is at the same LED position as the hour hand:
       - The actual LED index gets the **minute color**.
       - The adjacent LEDs to the left and right (`(minute_index - 1 + x) % x` and `(minute_index + 1) % x`) will display a **faded hour color** to ensure the hour position is still recognizable!

4. **Sunrise/Sunset and Dimming Schedule**:
   - Configurable mode: Set manual times (e.g. dawn at 6:00, dusk at 18:00) OR dynamically fetch locale dusk/dawn times through the internet.
   - Configurable locale settings (Latitude/Longitude, or Timezone) available via the Web GUI.
