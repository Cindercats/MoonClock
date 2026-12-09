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

        this.config = {
            ledCount: 190,
            colorHour: '#ff0000',
            colorMinute: '#00ff00',
            colorMoonArc: '#ffffff',
            brightnessDay: 1.0,
            brightnessNight: 0.1,
            dimmingMode: 'internet',
            isTimeLive: true,
            isMoonLive: false,
            clockEnabled: true,
            manualTimeMinutes: 720,
            manualMoonAge: 0.5,
            moonArcAngleOffset: 90,
            moonArcRotationEnabled: false,
            moonArcRotationDirection: 'cw',
            moonArcRotationPeriod: 24,
            timerScheduleEnabled: false,
            timerOffHour: 23,
            timerOnHour: 6
        };

        this.initEventListeners();
        this.runLoop();
    }

    initEventListeners() {
        const get = (id) => document.getElementById(id);
        
        get('inputLedCount').oninput = (e) => { this.config.ledCount = parseInt(e.target.value) || 60; };
        get('colorHour').oninput = (e) => { this.config.colorHour = e.target.value; };
        get('colorMinute').oninput = (e) => { this.config.colorMinute = e.target.value; };
        get('colorMoon').oninput = (e) => { this.config.colorMoonArc = e.target.value; };
        get('brightnessDay').oninput = (e) => { this.config.brightnessDay = parseFloat(e.target.value); };
        get('brightnessNight').oninput = (e) => { this.config.brightnessNight = parseFloat(e.target.value); };
        get('dimmingMode').onchange = (e) => { this.config.dimmingMode = e.target.value; };

        const tLive = get('btnLiveTime'), tPause = get('btnPauseTime');
        const mLive = get('btnLiveMoon'), mManual = get('btnManualMoon');
        const tSlider = get('timeSlider'), mSlider = get('moonSlider');

        tLive.onclick = () => { 
            this.config.isTimeLive = true; 
            tLive.classList.add('active'); tPause.classList.remove('active'); 
            tSlider.disabled = true; 
        };
        tPause.onclick = () => { 
            this.config.isTimeLive = false; 
            tPause.classList.add('active'); tLive.classList.remove('active'); 
            tSlider.disabled = false; 
        };
        mLive.onclick = () => { 
            this.config.isMoonLive = true; 
            mLive.classList.add('active'); mManual.classList.remove('active'); 
            mSlider.disabled = true; 
        };
        mManual.onclick = () => { 
            this.config.isMoonLive = false; 
            mManual.classList.add('active'); mLive.classList.remove('active'); 
            mSlider.disabled = false; 
        };

        tSlider.oninput = (e) => { if(!this.config.isTimeLive) this.config.manualTimeMinutes = parseInt(e.target.value); };
        mSlider.oninput = (e) => { this.config.manualMoonAge = parseFloat(e.target.value); };
        
        get('moonAngle').oninput = (e) => { this.config.moonArcAngleOffset = parseFloat(e.target.value); };
        get('moonRotate').onchange = (e) => { this.config.moonArcRotationEnabled = e.target.checked; };
        get('moonRotateDir').onchange = (e) => { this.config.moonArcRotationDirection = e.target.value; };
        get('moonRotatePeriod').oninput = (e) => { this.config.moonArcRotationPeriod = parseFloat(e.target.value) || 24; };
        get('timerEnabled').onchange = (e) => { this.config.timerScheduleEnabled = e.target.checked; };
        get('timerOffHour').oninput = (e) => { this.config.timerOffHour = parseInt(e.target.value) || 23; };
        get('timerOnHour').oninput = (e) => { this.config.timerOnHour = parseInt(e.target.value) || 6; };
        get('clockEnabled').onchange = (e) => { this.config.clockEnabled = e.target.checked; };
    }

    getMoonPhase(date) {
        const known = new Date('2024-01-11T11:57:00Z').getTime();
        const cycle = 29.5305877;
        const diff = (date.getTime() - known) / (1000 * 60 * 60 * 24);
        let p = (diff % cycle) / cycle;
        return p < 0 ? p + 1 : p;
    }

    getBrightness(h, m) {
        if (this.config.timerScheduleEnabled) {
            const off = this.config.timerOffHour;
            const on = this.config.timerOnHour;
            // Check if current hour is within off window
            let isOff = false;
            if (off < on) {
                isOff = (h >= off && h < on);
            } else {
                // Wraps around midnight (e.g., off at 23:00, on at 06:00)
                isOff = (h >= off || h < on);
            }
            if (isOff) return 0.0;
        }

        const t = h + m / 60, dawn = 6.5, dusk = 18.5, dur = 1.0;
        if (t >= dusk && t < dusk + dur) return this.config.brightnessDay - (this.config.brightnessDay - this.config.brightnessNight) * ((t - dusk) / dur);
        if (t >= dawn - dur && t < dawn) return this.config.brightnessNight + (this.config.brightnessDay - this.config.brightnessNight) * ((t - (dawn - dur)) / dur);
        if (t >= dusk + dur || t < dawn - dur) return this.config.brightnessNight;
        return this.config.brightnessDay;
    }

    runLoop() { setInterval(() => this.update(), 50); }

    update() {
        const now = new Date();
        let h, m, s, mp;
        if (this.config.isTimeLive) {
            h = now.getHours(); m = now.getMinutes(); s = now.getSeconds();
            document.getElementById('timeSlider').value = h * 60 + m;
        } else {
            const totalMins = this.config.manualTimeMinutes;
            h = Math.floor(totalMins / 60); m = totalMins % 60; s = 0;
        }
        
        mp = this.config.isMoonLive ? this.getMoonPhase(now) : this.config.manualMoonAge;
        
        const timeDisplay = String(h).padStart(2, '0') + ':' + String(m).padStart(2, '0') + ':' + String(s).padStart(2, '0');
        document.getElementById('currentTimeDisplay').innerText = timeDisplay;
        document.getElementById('moonPhaseDisplay').innerText = 'Phase: ' + Math.round(mp * 100) + '%';
        
        this.render(h, m, mp, this.getBrightness(h, m));
    }

    render(h, m, mp, br) {
        const x = this.config.ledCount, ctx = this.ctx;
        ctx.clearRect(0, 0, this.width, this.height);
        const buf = new Array(x).fill(null).map(() => ({ r: 0, g: 0, b: 0 }));
        
        const ratio = 1 - Math.abs(1 - 2 * mp), count = Math.round(ratio * x);
        if (count > 0) {
            let ang = this.config.moonArcAngleOffset;
            if (this.config.moonArcRotationEnabled) {
                const tm = this.config.isTimeLive ? (new Date().getHours() * 60 + new Date().getMinutes()) : this.config.manualTimeMinutes;
                const rotOffset = (tm / 60 / this.config.moonArcRotationPeriod) * 360;
                ang = (ang + (this.config.moonArcRotationDirection === 'cw' ? 1 : -1) * rotOffset + 360) % 360;
            }
            const ci = Math.round(((ang + 180) % 360) / 360 * x) % x, hs = Math.floor(count / 2), rgb = this.hexToRgb(this.config.colorMoonArc), fw = 20;
            for (let i = -hs; i <= hs; i++) {
                const idx = (ci + i + x) % x;
                let intensity = 1.0;
                if (count < x && hs - Math.abs(i) < fw) intensity = (hs - Math.abs(i)) / fw;
                buf[idx] = { r: Math.round(rgb.r * intensity), g: Math.round(rgb.g * intensity), b: Math.round(rgb.b * intensity) };
            }
        }

        if (this.config.clockEnabled) {
            const h6 = ((h - 6 + 12) % 12) + m / 60;
            const ih = Math.round((h6 / 12) * x) % x;
            const im = Math.round((m / 60 * x) + (x / 2)) % x;
            const hRgb = this.hexToRgb(this.config.colorHour), mRgb = this.hexToRgb(this.config.colorMinute);

            if (ih !== im) {
                buf[ih] = hRgb; buf[im] = mRgb;
            } else {
                buf[im] = mRgb;
                const fH = { r: hRgb.r * 0.6, g: hRgb.g * 0.6, b: hRgb.b * 0.6 };
                buf[(im - 1 + x) % x] = fH; buf[(im + 1) % x] = fH;
            }
        }

        const base = Math.PI / 2;
        for (let i = 0; i < x; i++) {
            const a = base + (i / x) * 2 * Math.PI, cx = this.centerX + this.radius * Math.cos(a), cy = this.centerY + this.radius * Math.sin(a), led = buf[i];
            const r = Math.round(led.r * br), g = Math.round(led.g * br), b = Math.round(led.b * br);
            ctx.beginPath(); ctx.arc(cx, cy, x > 120 ? 3.5 : 6, 0, 2 * Math.PI);
            if (r + g + b > 0) {
                ctx.fillStyle = 'rgb(' + r + ',' + g + ',' + b + ')';
                ctx.shadowColor = 'rgb(' + r + ',' + g + ',' + b + ')';
                ctx.shadowBlur = 8;
            } else {
                ctx.fillStyle = '#222'; ctx.shadowBlur = 0;
            }
            ctx.fill();
        }
    }

    hexToRgb(hex) {
        const b = parseInt(hex.replace('#', ''), 16);
        return { r: (b >> 16) & 255, g: (b >> 8) & 255, b: b & 255 };
    }
}

window.addEventListener('DOMContentLoaded', () => {
    window.moonClockSim = new MoonClockSimulator();
});
