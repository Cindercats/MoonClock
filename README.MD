moon clock

x number of lights starting at the 6 position and running clockwise round the circumference.
6 = #1
9 = #(x/4)
12 = #(x/2)
3 = #3*(x/4)

colours should be configurable through a web interface
the time and moon phase should be achived through the internet connection

a single light shows hour
a single light shows minutes

the phase of the moon is shown through a arc of white lights acroos the circumference... expanding as the moon waxes and contracting as the moon wanes 
New Moon - no lights
Full Moon - all lights

during the daylight hours the brightness is at full strength (configurable in the web interface)
gently dimming at dusk to minimal lighting (configurable)


The project is to be developed for an esp32 and a strip of ws5211b LED lights (length to be confirmed)

The project should first be written to show a graphical representation of the lighting on screen and then be able to be compiled and dropped onto the development board.
All code should be documented and easy to maintain.
All inline documentation 

A development plan should be created and then followed 
All varables and functions should be documented and referred to before writing or changing any code.
Refactoring should be considered and reccommended where needed at each stage.  
No changes to existing code should be made outside of the requested change currently being handled.

A test harness and set of tests should be written to ensure no functionality is broken during the writting

---

## Current Status: Phase 3 Complete

### Accomplishments:
1.  **Project Foundation**: Established folder structure and coding standards (`docs/DICTIONARY.md`).
2.  **Core Mathematics**: Implemented circular mapping (index 0 at 6 o'clock) and lunar phase arc algorithms.
3.  **Interactive Simulator**: Developed a full HTML5 Canvas visualizer (`simulator/index.html`) allowing real-time testing of:
    *   Time mapping and hand positioning.
    *   Moon phase expansion/contraction with soft-faded boundaries.
    *   Brightness dimming logic.
    *   LED overlap rules (Faded hour indicators when minute hand overlaps).
4.  **Test Suite**: Created automated Node.js unit tests (`tests/simulator.test.js`) verifying math integrity.

### Next Steps:
*   **Phase 4**: Begin ESP32 Firmware implementation (PlatformIO).
*   **Phase 5**: Web Configuration Interface integration on the hardware.

