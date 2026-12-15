#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>Moon Clock Control</title>
    <style>
        body { font-family: sans-serif; background: #121212; color: #fff; padding: 20px; }
        .container { max-width: 400px; margin: auto; background: #1e1e1e; padding: 20px; border-radius: 8px; }
        .row { margin: 10px 0; display: flex; justify-content: space-between; }
        button { background: #0288d1; color: white; border: none; padding: 10px; width: 100%; cursor: pointer; }
    </style>
</head>
<body>
    <div class="container">
        <h2>Moon Clock Control</h2>
        
        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Time & Testing</h3>
            <div class="row"><label>Show Clock Hands:</label><input type="checkbox" id="clockEnabled"></div>
            <div class="row"><label>Manual Hour (0-23):</label><input type="number" id="testHour" min="0" max="23"></div>
            <div class="row"><label>Manual Minute (0-59):</label><input type="number" id="testMinute" min="0" max="59"></div>
            <div class="row"><label>Use Manual Time:</label><input type="checkbox" id="useManualTime"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Moon Phase Arc</h3>
            <div class="row"><label>Center Angle (0-360°):</label><input type="number" id="moonAngle" min="0" max="359"></div>
            <div class="row"><label>Auto-Rotate:</label><input type="checkbox" id="moonRotate"></div>
            <div class="row"><label>Rotation Direction:</label><select id="moonRotateDir"><option value="cw">Clockwise</option><option value="ccw">Anticlockwise</option></select></div>
            <div class="row"><label>Rotation Period (Hours):</label><input type="number" id="moonRotatePeriod"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>LED Ring & Colors</h3>
            <div class="row"><label>LED Count:</label><input type="number" id="ledCount"></div>
            <div class="row"><label>Hour Hand Color:</label><input type="color" id="colorHour"></div>
            <div class="row"><label>Minute Hand Color:</label><input type="color" id="colorMinute"></div>
            <div class="row"><label>Moon Arc Color:</label><input type="color" id="colorMoonArc"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Brightness & Schedule</h3>
            <div class="row"><label>Day Brightness:</label><input type="range" id="brightnessDay" min="0.1" max="1" step="0.05"></div>
            <div class="row"><label>Night Brightness:</label><input type="range" id="brightnessNight" min="0" max="0.5" step="0.02"></div>
            <div class="row"><label>Enable Timer Schedule:</label><input type="checkbox" id="timerScheduleEnabled"></div>
            <div class="row"><label>Turn Off Hour (0-23):</label><input type="number" id="timerOffHour" min="0" max="23"></div>
            <div class="row"><label>Turn On Hour (0-23):</label><input type="number" id="timerOnHour" min="0" max="23"></div>
        </div>

        <button onclick="saveSettings()">Save All Settings</button>
    </div>
    <script>
        async function fetchConfig() {
            try {
                let res = await fetch('/config');
                let data = await res.json();
                document.getElementById('clockEnabled').checked = data.clockEnabled;
                document.getElementById('testHour').value = data.testHour;
                document.getElementById('testMinute').value = data.testMinute;
                document.getElementById('useManualTime').checked = data.useManualTime;
                document.getElementById('moonAngle').value = data.moonArcAngleOffset;
                document.getElementById('moonRotate').checked = data.moonArcRotationEnabled;
                document.getElementById('moonRotateDir').value = data.moonArcRotationDirection;
                document.getElementById('moonRotatePeriod').value = data.moonArcRotationPeriod;
                document.getElementById('ledCount').value = data.ledCount;
                document.getElementById('colorHour').value = data.colorHour;
                document.getElementById('colorMinute').value = data.colorMinute;
                document.getElementById('colorMoonArc').value = data.colorMoonArc;
                document.getElementById('brightnessDay').value = data.brightnessDay;
                document.getElementById('brightnessNight').value = data.brightnessNight;
                document.getElementById('timerScheduleEnabled').checked = data.timerScheduleEnabled;
                document.getElementById('timerOffHour').value = data.timerOffHour;
                document.getElementById('timerOnHour').value = data.timerOnHour;
            } catch(e) { console.error('Error fetching config:', e); }
        }
        async function saveSettings() {
            let data = {
                clockEnabled: document.getElementById('clockEnabled').checked,
                testHour: parseInt(document.getElementById('testHour').value),
                testMinute: parseInt(document.getElementById('testMinute').value),
                useManualTime: document.getElementById('useManualTime').checked,
                moonArcAngleOffset: parseFloat(document.getElementById('moonAngle').value),
                moonArcRotationEnabled: document.getElementById('moonRotate').checked,
                moonArcRotationDirection: document.getElementById('moonRotateDir').value,
                moonArcRotationPeriod: parseFloat(document.getElementById('moonRotatePeriod').value),
                ledCount: parseInt(document.getElementById('ledCount').value),
                colorHour: document.getElementById('colorHour').value,
                colorMinute: document.getElementById('colorMinute').value,
                colorMoonArc: document.getElementById('colorMoonArc').value,
                brightnessDay: parseFloat(document.getElementById('brightnessDay').value),
                brightnessNight: parseFloat(document.getElementById('brightnessNight').value),
                timerScheduleEnabled: document.getElementById('timerScheduleEnabled').checked,
                timerOffHour: parseInt(document.getElementById('timerOffHour').value),
                timerOnHour: parseInt(document.getElementById('timerOnHour').value)
            };
            let res = await fetch('/update', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(data)
            });
            if (res.ok) {
                alert('All Settings Saved Successfully!');
            } else {
                let txt = await res.text();
                alert('Failed to save settings (' + res.status + '): ' + txt);
            }
        }
        window.onload = fetchConfig;
    </script>
</body>
</html>
)rawliteral";

#endif
