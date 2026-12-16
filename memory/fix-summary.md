# Fix Summary: MoonClock Save Settings and Status Light

## Issues Fixed

### 1. Save Settings Hangs on `/update` Endpoint
**Root cause**: The `/update` HTTP POST handler sent `request->send(200)` immediately without parsing the JSON body. The body parser callback was never executed because the response was already sent.

**Fix** (`firmware/src/Network.cpp`):
- Process JSON body first, update all config values
- Save config to Preferences via `saveConfig(config)`
- Then set `shouldRestart = true` and call `ESP.restart()`

### 2. Add Status Light on LED 1
**Behavior**:
- **Blink Amber** when in AP Mode (no WiFi SSID)
- **Flash Green** whilst connecting to WiFi
- **Solid Green for 5 seconds** when connected to WiFi

**File**: `firmware/src/main.cpp`

### 3. Restore Deleted Engine Files
Created `firmware/include/Engine.h` and `firmware/src/Engine.cpp` with:
- `hexToRgb()` - hex color conversion
- `mapTimeToLEDIndices()` - time-to-LED position mapping
- `calculateCurrentBrightness()` - brightness with timer schedule
- `generateLEDStripBuffer()` - full LED buffer with moon arc and clock hands

### 4. Updated Config.h
Restored all MoonClock configuration fields needed for the Engine functionality.

## Files Modified
- `firmware/include/Config.h` - Added missing config fields
- `firmware/include/Engine.h` - New file (was deleted)
- `firmware/src/Engine.cpp` - New file (was deleted)
- `firmware/src/main.cpp` - Integrated Engine + status light logic
- `firmware/src/Network.cpp` - Fixed save/settings hang issue

## Files Untracked (new)
- `firmware/include/Network.h` - Original file from repo
- `firmware/src/Network.cpp` - Original file from repo (modified for fix)