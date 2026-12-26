> **Kept as history.** This describes the first version of the project. For how it works now, see `DEVELOPMENT.md`.

# System Dictionary, Configurations and Function Registry

This document defines the core data structures, configurable parameters, variables, and algorithms for the Moon Clock project. All variable names, constants, API names, and function names must be registered here prior to being implemented or altered.

---

## 1. Global Configurations & Settings Schema

These settings are stored persistently (using ESP32 Preferences/LittleFS and local Web Storage in the simulator) and are synchronized via the Web Configuration Interface.

| Parameter | Type | Default Value | Description |
| :--- | :--- | :--- | :--- |
| `ledCount` (`x`) | Integer | `190` | Number of addressable LEDs in the ring (must be divisible by 4 for perfect alignment). |
| `colorHour` | RGB Color | `#FF0000` (Red) | Color used to render the hour hand LED. |
| `colorMinute` | RGB Color | `#00FF00` (Green) | Color used to render the minute hand LED. |
| `colorMoonArc` | RGB Color | `#FFFFFF` (White) | Color used to render the moon phase background/arc. |
| `brightnessDay` | Float (0.0-1.0) | `1.0` | Maximum LED strip brightness during daylight hours. |
| `brightnessNight` | Float (0.0-1.0) | `0.1` | Minimum LED strip brightness during nighttime/dusk. |
| `timeZone` | String/Float | `0.0` (UTC) | Timezone offset in hours (e.g., +1.0, -5.0). |
| `useNtp` | Boolean | `true` | Enable NTP (Internet Time) synchronization. |
| `ssid` | String | `""` | Wi-Fi Access Point Name. |
| `password` | String | `""` | Wi-Fi Password. |
| `dimmingMode` | String | `"internet"` | Dynamic dimming mode: `"manual"` or `"internet"`. |
| `duskHour` | Integer | `18` (6 PM) | Hour at which dimming starts (Manual mode). |
| `dawnHour` | Integer | `6` (6 AM) | Hour at which dimming starts (Manual mode). |
| `dimmingDuration` | Integer | `60` | Duration (in minutes) for the smooth linear dimming transition. |
| `timerScheduleEnabled` | Boolean | `false` | Enable automated On/Off timer schedule. |
| `timerOffHour` | Integer | `23` | Hour of day (0-23) to turn the LED strip completely Off. |
| `timerOnHour` | Integer | `6` | Hour of day (0-23) to turn the LED strip back On. |
| `latitude` | Float | `51.5074` | Latitude for dynamic sunrise/sunset time calculations (Default: London). |
| `longitude` | Float | `-0.1278` | Longitude for dynamic sunrise/sunset time calculations (Default: London). |
| `moonArcAngleOffset` | Float | `90.0` | Configurable arc orientation center angle offset (0 to 360 degrees, 12 o'clock = 0°, 3 o'clock = 90°). |
| `moonArcRotationEnabled` | Boolean | `false` | Enable automated time-based rotation of the moon arc. |
| `moonArcRotationDirection` | String | `"cw"` | Rotation direction: `"cw"` (clockwise) or `"ccw"` (anticlockwise). |
| `moonArcRotationPeriod` | Float | `24.0` | Period in hours for one complete 360-degree rotation. |
| `moonArcMode` | String | `"manual_angle"`| Moon display mode: `"manual_angle"` or `"uk_hemisphere"`. |

---

## 2. Core Functional Algorithms

### A. Hour & Minute Hand Mapping & Layering
For an LED count of $x$:
- Minute LED index: `indexMinute = round((minute / 60) * x) % x`.
- Hour LED index (fractional to show smooth motion): `indexHour = round((((hour % 12) + minute/60) / 12) * x) % x`.
- **Overlap Strategy**:
  - Render Moon Arc as Background (Layer 0).
  - Render Indicators (Layer 1):
    - If `indexHour != indexMinute`:
      - Set `ledBuffer[indexHour] = colorHour`.
      - Set `ledBuffer[indexMinute] = colorMinute`.
    - If `indexHour == indexMinute` (Overlap Condition):
      - Set `ledBuffer[indexMinute] = colorMinute`.
      - Set `ledBuffer[(indexMinute - 1 + x) % x] = fadeColor(colorHour, 0.5)` (Left adjacent showing faded hour color).
      - Set `ledBuffer[(indexMinute + 1) % x] = fadeColor(colorHour, 0.5)` (Right adjacent showing faded hour color).

### B. Moon Phase Arc Calculation with Faded Ends
- **Moon Phase Cycle**: 0.0 to 1.0 (0.0 = New Moon, 0.5 = Full Moon, 1.0 = next New Moon).
- **Arc Coverage**: At phase 0.5, arc expands to cover $x$ LEDs. Let coverage ratio $R = 1.0 - |1.0 - (2 \times \text{phaseFraction})|$.
- **Target Count**: $N_{\text{active}} = R \times x$.
- **Visual Fading**: For the boundary LEDs of the arc, a progressive cosine or linear fading factor is applied:
  $$\text{Intensity}(i) = \max\left(0, 1 - \frac{|i - c|}{w}\right)$$
  where $c$ is the center of the arc, and $w$ is the half-width. Boundaries will fade softly to 0.
- **Northern Hemisphere Orientation**: For UK coordinates, Waxing Moon grows from the right side of the circle to the left, and Waning Moon contracts from right to left.
### C. Brightness Auto-Dimming Interpolation
- Fetch local sunrise/sunset (dusk/dawn) times via timezone database or offline dynamic calculations.
- Smooth linear transitions are executed across `dimmingDuration` (in minutes).
---

## 3. Function & Variable Registry

### C++ Firmware Architecture
