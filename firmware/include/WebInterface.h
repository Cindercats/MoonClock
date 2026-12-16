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
        .row { margin: 10px 0; display: flex; justify-content: space-between; align-items: center; }
        button { background: #0288d1; color: white; border: none; padding: 10px; width: 100%; cursor: pointer; margin-top: 20px; }
        h3 { border-bottom: 1px solid #444; padding-bottom: 5px; margin-top: 15px; }
    </style>
</head>
<body>
    <div class="container">
        <h2>Moon Clock Control</h2>
        <div id="versionDisplay" style="color:#888; font-size: 0.8em; margin-bottom: 15px;">Version 0.3.1</div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Time & Testing</h3>
            <div class="row"><label>Show Clock Hands:</label><input type="checkbox" id="clockEnabled"></div>
            <div class="row"><label>Manual Hour (0-23):</label><input type="number" id="testHour" min="0" max="23"></div>
            <div class="row"><label>Manual Minute (0-59):</label><input type="number" id="testMinute" min="0" max="59"></div>
            <div class="row"><label>Use Manual Time:</label><input type="checkbox" id="useManualTime"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Moon Phase</h3>
            <div class="row"><label>Arc Center Angle (0-359):</label><input type="number" id="moonArcAngleOffset" min="0" max="359"></div>
            <div class="row"><label>Manual Phase (0-1):</label><input type="number" id="moonPhase" min="0" max="1" step="0.01"></div>
            <div class="row"><label>Use Manual Phase:</label><input type="checkbox" id="useManualMoonPhase"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>LED Ring & Colors</h3>
            <div class="row"><label>LED Count:</label><input type="number" id="ledCount"></div>
            <div class="row"><label>Color Order:</label>
                <select id="colorOrder">
                    <option value="rgb">RGB</option>
                    <option value="grb">GRB</option>
                    <option value="brg">BRG (Standard)</option>
                    <option value="bgr">BGR</option>
                    <option value="rbg">RBG</option>
                    <option value="gbr">GBR</option>
                </select>
            </div>
            <div class="row"><label>Ring Offset (LEDs):</label><input type="number" id="ringOffset" min="0" max="197"></div>
            <div class="row"><label>Hour Hand Color:</label><input type="color" id="colorHour"></div>
            <div class="row"><label>Minute Hand Color:</label><input type="color" id="colorMinute"></div>
            <div class="row"><label>Moon Color:</label><input type="color" id="colorMoon"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Brightness & Visibility</h3>
            <div class="row"><label>Day Brightness:</label><input type="range" id="brightnessDay" min="0.1" max="1" step="0.05"></div>
            <div class="row"><label>Night Brightness:</label><input type="range" id="brightnessNight" min="0" max="0.5" step="0.02"></div>
            <div class="row"><label>Display Time (Test):</label><input type="checkbox" id="displayTime"></div>
        </div>

        <button onclick="saveSettings()">Save All Settings</button>
        <div id="status" style="margin-top: 10px; text-align: center; color: #4caf50;"></div>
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
                document.getElementById('moonArcAngleOffset').value = data.moonArcAngleOffset;
                document.getElementById('moonPhase').value = data.moonPhase;
                document.getElementById('useManualMoonPhase').checked = data.useManualMoonPhase;
                document.getElementById('ledCount').value = data.ledCount;
                document.getElementById('colorOrder').value = data.colorOrder;
                document.getElementById('ringOffset').value = data.ringOffset;
                document.getElementById('colorHour').value = data.colorHour;
                document.getElementById('colorMinute').value = data.colorMinute;
                document.getElementById('colorMoon').value = data.colorMoon;
                document.getElementById('brightnessDay').value = data.brightnessDay;
                document.getElementById('brightnessNight').value = data.brightnessNight;
                document.getElementById('displayTime').checked = data.displayTime;
            } catch(e) { console.error('Error fetching config:', e); }
        }
        async function saveSettings() {
            let status = document.getElementById('status');
            status.innerText = 'Saving...';
            let data = {
                clockEnabled: document.getElementById('clockEnabled').checked,
                testHour: parseInt(document.getElementById('testHour').value),
                testMinute: parseInt(document.getElementById('testMinute').value),
                useManualTime: document.getElementById('useManualTime').checked,
                moonArcAngleOffset: parseFloat(document.getElementById('moonArcAngleOffset').value),
                moonPhase: parseFloat(document.getElementById('moonPhase').value),
                useManualMoonPhase: document.getElementById('useManualMoonPhase').checked,
                ledCount: parseInt(document.getElementById('ledCount').value),
                colorOrder: document.getElementById('colorOrder').value,
                ringOffset: parseInt(document.getElementById('ringOffset').value),
                colorHour: document.getElementById('colorHour').value,
                colorMinute: document.getElementById('colorMinute').value,
                colorMoon: document.getElementById('colorMoon').value,
                brightnessDay: parseFloat(document.getElementById('brightnessDay').value),
                brightnessNight: parseFloat(document.getElementById('brightnessNight').value),
                displayTime: document.getElementById('displayTime').checked
            };
            try {
                let res = await fetch('/update', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify(data)
                });
                if (res.ok) {
                    status.innerText = 'All Settings Saved Successfully!';
                    setTimeout(() => { status.innerText = ''; }, 3000);
                } else {
                    let txt = await res.text();
                    status.innerText = 'Failed: ' + txt;
                }
            } catch(e) { status.innerText = 'Error: ' + e; }
        }
        window.onload = fetchConfig;
    </script>
</body>
</html>
)rawliteral";

#endif
