// Moon Clock Simulator Core Engine
// Implements mathematical LED mapping, moon phase arc with faded ends, overlap rules, and brightness control.

class MoonClockSimulator {
    constructor() {
        this.canvas = document.getElementById('ledCanvas');
        this.ctx = this.canvas.getContext('2d');
        this.width = this.canvas.width;
        this.height = this.canvas.height;
        this.centerX = this.width / 2;
        this.centerY = this.height / 2;
        this.radius = 240;

        // Configuration state
        this.config = {
            ledCount: 190,
            colorHour: '#ff0000',
            colorMinute: '#00ff00',
            colorMoonArc: '#ffffff',
            brightnessDay: 1.0,
            brightnessNight: 0.1,
            dimmingMode: 'internet',
            isLive: true,
            manualTimeMinutes: 720, // 12:00 PM
            manualMoonAge: 0.5     // Full Moon
        };

        this.initEventListeners();
        this.runLoop();
    }

    initEventListeners() {
        document.getElementById('inputLedCount').addEventListener('input', (e) => {
            this.config.ledCount = parseInt(e.target.value) || 60;
        });
        document.getElementById('colorHour').addEventListener('input', (e) => {
            this.config.colorHour = e.target.value;
        });
        document.getElementById('colorMinute').addEventListener('input', (e) => {
            this.config.colorMinute = e.target.value;
        });
        document.getElementById('colorMoon').addEventListener('input', (e) => {
            this.config.colorMoonArc = e.target.value;
        });
        document.getElementById('brightnessDay').addEventListener('input', (e) => {
            this.config.brightnessDay = parseFloat(e.target.value);
        });
        document.getElementById('brightnessNight').addEventListener('input', (e) => {
            this.config.brightnessNight = parseFloat(e.target.value);
        });
        document.getElementById('dimmingMode').addEventListener('change', (e) => {
            this.config.dimmingMode = e.target.value;
        });

        const btnLive = document.getElementById('btnLiveTime');
        const btnPause = document.getElementById('btnPauseTime');
        const timeSlider = document.getElementById('timeSlider');
        const moonSlider = document.getElementById('moonSlider');

        btnLive.addEventListener('click', () => {
            this.config.isLive = true;
            btnLive.classList.add('active');
            btnPause.classList.remove('active');
            timeSlider.disabled = true;
        });

        btnPause.addEventListener('click', () => {
            this.config.isLive = false;
            btnPause.classList.add('active');
            btnLive.classList.remove('active');
            timeSlider.disabled = false;
        });

        timeSlider.addEventListener('input', (e) => {
            if (!this.config.isLive) {
                this.config.manualTimeMinutes = parseInt(e.target.value);
            }
        });

        moonSlider.addEventListener('input', (e) => {
            this.config.manualMoonAge = parseFloat(e.target.value);
        });
    }

    // Calculate Moon Phase Fraction (0.0 = New, 0.5 = Full, 1.0 = New)
    getMoonPhase(date) {
        if (!this.config.isLive) {
            return this.config.manualMoonAge;
        }
        // Approximate lunar cycle (29.53 days) relative to known new moon epoch
        const knownNewMoon = new Date('2024-01-11T11:57:00Z').getTime();
        const lunarCycleDays = 29.53058770576;
        const diffDays = (date.getTime() - knownNewMoon) / (1000 * 60 * 60 * 24);
        const phase = (diffDays % lunarCycleDays) / lunarCycleDays;
        return phase < 0 ? phase + 1 : phase;
    }

    // Calculate Current Brightness based on Day/Night & Dimming curve
    getCurrentBrightness(hours, minutes) {
        const timeFraction = hours + minutes / 60.0;
        // Simple UK approximate sunrise (06:30) and sunset (18:30)
        const dawn = 6.5;
        const dusk = 18.5;
        const transitionHours = 1.0;

        let brightness = this.config.brightnessDay;
        if (this.config.dimmingMode === 'internet' || this.config.dimmingMode === 'manual') {
            if (timeFraction >= dusk && timeFraction < dusk + transitionHours) {
                const progress = (timeFraction - dusk) / transitionHours;
                brightness = this.config.brightnessDay - (this.config.brightnessDay - this.config.brightnessNight) * progress;
            } else if (timeFraction >= dawn - transitionHours && timeFraction < dawn) {
                const progress = (timeFraction - (dawn - transitionHours)) / transitionHours;
                brightness = this.config.brightnessNight + (this.config.brightnessDay - this.config.brightnessNight) * progress;
            } else if (timeFraction >= dusk + transitionHours || timeFraction < dawn - transitionHours) {
                brightness = this.config.brightnessNight;
            }
        }
        return Math.max(0.05, Math.min(1.0, brightness));
    }

    runLoop() {
        setInterval(() => {
            this.updateAndRender();
        }, 50); // ~20 FPS simulation render loop
    }

    updateAndRender() {
        let hours, minutes, seconds, moonPhase;

        const now = new Date();
        if (this.config.isLive) {
            hours = now.getHours();
            minutes = now.getMinutes();
            seconds = now.getSeconds();
            moonPhase = this.getMoonPhase(now);
            
            // Sync time slider with live time
            document.getElementById('timeSlider').value = hours * 60 + minutes;
        } else {
            const totalMins = this.config.manualTimeMinutes;
            hours = Math.floor(totalMins / 60);
            minutes = totalMins % 60;
            seconds = 0;
            moonPhase = this.config.manualMoonAge;
        }

        // Format time display
        const timeStr = `${String(hours).padStart(2, '0')}:${String(minutes).padStart(2, '0')}:${String(seconds).padStart(2, '0')}`;
        document.getElementById('currentTimeDisplay').innerText = timeStr;

        // Format moon phase display
        let phaseName = "New Moon";
        if (moonPhase > 0.03 && moonPhase < 0.22) phaseName = "Waxing Crescent";
        else if (moonPhase >= 0.22 && moonPhase <= 0.28) phaseName = "First Quarter";
        else if (moonPhase > 0.28 && moonPhase < 0.47) phaseName = "Waxing Gibbous";
        else if (moonPhase >= 0.47 && moonPhase <= 0.53) phaseName = "Full Moon";
        else if (moonPhase > 0.53 && moonPhase < 0.72) phaseName = "Waning Gibbous";
        else if (moonPhase >= 0.72 && moonPhase <= 0.78) phaseName = "Last Quarter";
        else if (moonPhase > 0.78 && moonPhase < 0.97) phaseName = "Waning Crescent";
        document.getElementById('moonPhaseDisplay').innerText = `${phaseName} (${Math.round(moonPhase * 100)}%)`;

        const brightness = this.getCurrentBrightness(hours, minutes);
        this.renderLEDs(hours, minutes, moonPhase, brightness);
    }

    renderLEDs(hours, minutes, moonPhase, brightness) {
        const x = this.config.ledCount;
        const ctx = this.ctx;
        ctx.clearRect(0, 0, this.width, this.height);

        // 1. Initialize LED color buffer with Black/Off
        const ledBuffer = new Array(x).fill(null).map(() => ({ r: 0, g: 0, b: 0 }));

        // 2. Calculate Moon Phase Arc (Background Layer 0)
        // Illumination ratio 0.0 to 1.0
        const illumRatio = 1.0 - Math.abs(1.0 - (2.0 * moonPhase));
        const activeArcCount = Math.round(illumRatio * x);

        if (activeArcCount > 0) {
            // UK Northern Hemisphere orientation: Waxing grows from right side (approx 3 o'clock / index 3x/4)
            const centerIndex = Math.round(3 * x / 4) % x;
            const halfSpan = Math.floor(activeArcCount / 2);
            const moonRgb = this.hexToRgb(this.config.colorMoonArc);

            const fadeWidth = 20; // Number of LEDs to fade at the ends
            for (let i = -halfSpan; i <= halfSpan; i++) {
                const ledIdx = (centerIndex + i + x) % x;
                
                let intensity = 1.0;
                if (activeArcCount < x) {
                    // Calculate distance from ends for fading
                    const distFromEnd = halfSpan - Math.abs(i);
                    if (distFromEnd < fadeWidth) {
                        intensity = distFromEnd / fadeWidth;
                    }
                }

                // Blend with existing (for overlapping fades if needed, though here we just overwrite)
                ledBuffer[ledIdx] = {
                    r: Math.round(moonRgb.r * intensity),
                    g: Math.round(moonRgb.g * intensity),
                    b: Math.round(moonRgb.b * intensity)
                };
            }
        }

        // 3. Calculate Hour and Minute Hand Indices
        // 6 o'clock is index 0, clockwise.
        // 12 o'clock is index x/2.
        const hoursFrom6 = ((hours - 6 + 12) % 12) + (minutes / 60.0);
        const indexHour = Math.round((hoursFrom6 / 12.0) * x) % x;
        const indexMinute = Math.round(((minutes / 60.0) * x) + (x / 2)) % x;

        const hourRgb = this.hexToRgb(this.config.colorHour);
        const minuteRgb = this.hexToRgb(this.config.colorMinute);

        // 4. Overlap & Indicator Blending Rule
        if (indexHour !== indexMinute) {
            ledBuffer[indexHour] = hourRgb;
            ledBuffer[indexMinute] = minuteRgb;
        } else {
            // Overlap condition: Minute color on center, faded hour color on adjacent left/right
            ledBuffer[indexMinute] = minuteRgb;
            const leftAdj = (indexMinute - 1 + x) % x;
            const rightAdj = (indexMinute + 1) % x;
            const fadedHour = { r: Math.round(hourRgb.r * 0.6), g: Math.round(hourRgb.g * 0.6), b: Math.round(hourRgb.b * 0.6) };
            ledBuffer[leftAdj] = fadedHour;
            ledBuffer[rightAdj] = fadedHour;
        }

        // 5. Draw LEDs onto Canvas Circular Ring with Brightness applied
        const angleStep = (2 * Math.PI) / x;
        // Since index 0 is at 6 o'clock (PI / 2 radians in standard canvas coords), we offset
        const baseAngle = Math.PI / 2;

        for (let i = 0; i < x; i++) {
            // Clockwise movement around the circle
            const angle = baseAngle + (i / x) * (2 * Math.PI);
            const cx = this.centerX + this.radius * Math.cos(angle);
            const cy = this.centerY + this.radius * Math.sin(angle);

            const led = ledBuffer[i];
            const finalR = Math.min(255, Math.round(led.r * brightness));
            const finalG = Math.min(255, Math.round(led.g * brightness));
            const finalB = Math.min(255, Math.round(led.b * brightness));

            ctx.beginPath();
            ctx.arc(cx, cy, x > 120 ? 3.5 : 6, 0, 2 * Math.PI);
            
            if (finalR > 0 || finalG > 0 || finalB > 0) {
                ctx.fillStyle = `rgb(${finalR}, ${finalG}, ${finalB})`;
                ctx.shadowColor = `rgb(${finalR}, ${finalG}, ${finalB})`;
                ctx.shadowBlur = 8;
            } else {
                ctx.fillStyle = '#222222';
                ctx.shadowBlur = 0;
            }
            ctx.fill();
        }
    }

    hexToRgb(hex) {
        const bigint = parseInt(hex.replace('#', ''), 16);
        return {
            r: (bigint >> 16) & 255,
            g: (bigint >> 8) & 255,
            b: bigint & 255
        };
    }
}

// Initialize simulator on window load
window.addEventListener('DOMContentLoaded', () => {
    window.moonClockSim = new MoonClockSimulator();
});
