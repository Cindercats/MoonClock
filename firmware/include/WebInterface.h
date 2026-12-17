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
        <div id="versionDisplay" style="color:#888; font-size: 0.8em; margin-bottom: 15px;">Version 0.5.0</div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Time & Testing</h3>
            <div class="row"><label>Show Clock Hands:</label><input type="checkbox" id="clockEnabled"></div>
            <div class="row"><label>Manual Hour (0-23):</label><input type="number" id="testHour" min="0" max="23"></div>
            <div class="row"><label>Manual Minute (0-59):</label><input type="number" id="testMinute" min="0" max="59"></div>
            <div class="row"><label>Use Manual Time:</label><input type="checkbox" id="useManualTime"></div>
        </div>

        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Moon Phase</h3>
            <!-- CHANGED: live moon angle with manual override -->
            <div id="liveAngle" style="color:#888;"></div>
            <div class="row"><label>Use Manual Arc Angle:</label><input type="checkbox" id="useManualArcAngle"></div>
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

        <!-- CHANGED: new day/night and location section -->
        <div style="background:#2a2a2a; padding:10px; border-radius:6px; margin-bottom:10px;">
            <h3>Day &amp; Night</h3>
            <div id="todayTimes" style="color:#888;"></div>
            <div class="row"><label>Location:</label>
                <select id="city" onchange="pickCity()">
                    <option value="51.5,-0.1">London</option>
                    <option value="55.86,-4.25">Glasgow</option>
                    <option value="">Custom</option>
                </select>
            </div>
            <div class="row"><label>Search Town:</label><input type="text" id="search"></div>
            <button style="margin-top:0" onclick="searchTown()">Search</button>
            <div class="row"><select id="results" style="width:100%" onchange="pickResult()"></select></div>
            <div style="font-size:0.7em; color:#888;">Search by <a href="https://open-meteo.com/" style="color:#888;">Open-Meteo.com</a></div>
            <div class="row"><label>Latitude:</label><input type="number" id="latitude" step="0.01" oninput="matchCity()"></div>
            <div class="row"><label>Longitude:</label><input type="number" id="longitude" step="0.01" oninput="matchCity()"></div>
            <div class="row"><label>Use Manual Times:</label><input type="checkbox" id="useManualDayNight"></div>
            <div class="row"><label>Day Starts:</label><input type="time" id="dayStart"></div>
            <div class="row"><label>Night Starts:</label><input type="time" id="nightStart"></div>
        </div>

        <button onclick="saveSettings()">Save All Settings</button>
        <div id="status" style="margin-top: 10px; text-align: center; color: #4caf50;"></div>
    </div>
    <script>
        // CHANGED: helpers for the day/night and location section
        const el = id => document.getElementById(id);
        const toText = m => String(Math.floor(m / 60) % 24).padStart(2, '0') + ':' + String(m % 60).padStart(2, '0');
        const toMinutes = t => t ? Number(t.split(':')[0]) * 60 + Number(t.split(':')[1]) : null;

        function setLocation(lat, lon) {
            el('latitude').value = Number(lat).toFixed(2);
            el('longitude').value = Number(lon).toFixed(2);
            matchCity();
        }
        function matchCity() {
            const match = [...el('city').options].find(o => {
                const [lat, lon] = o.value.split(',').map(Number);
                return o.value && Math.abs(lat - el('latitude').value) < 0.01 && Math.abs(lon - el('longitude').value) < 0.01;
            });
            el('city').value = match ? match.value : '';
        }
        function pickCity() {
            if (el('city').value) setLocation(...el('city').value.split(','));
        }
        async function searchTown() {
            const list = el('results');
            list.replaceChildren(new Option('Searching...', ''));
            try {
                const res = await fetch('https://geocoding-api.open-meteo.com/v1/search?count=8&name=' + encodeURIComponent(el('search').value.trim()));
                const found = (await res.json()).results || [];
                list.replaceChildren(new Option(found.length ? 'Choose a match...' : 'No matches found', ''));
                for (const p of found) {
                    const label = [p.name, p.admin1, p.country].filter(Boolean).join(', ');
                    list.add(new Option(label, p.latitude + ',' + p.longitude));
                }
            } catch(e) { list.replaceChildren(new Option('Search failed (internet needed)', '')); }
        }
        function pickResult() {
            if (el('results').value) setLocation(...el('results').value.split(','));
        }
        function showToday(data) {
            el('todayTimes').innerText = 'Today: day from ' + toText(data.todayDayStart) + ', night from ' + toText(data.todayNightStart);
        }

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
                // CHANGED: fill in the day/night and location fields
                el('useManualDayNight').checked = data.useManualDayNight;
                el('dayStart').value = toText(data.dayStartMinutes);
                el('nightStart').value = toText(data.nightStartMinutes);
                setLocation(data.latitude, data.longitude);
                showToday(data);
                // CHANGED: live moon angle
                el('useManualArcAngle').checked = data.useManualArcAngle;
                el('liveAngle').innerText = 'Live moon angle now: ' + data.liveArcAngle + ' degrees';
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
                displayTime: document.getElementById('displayTime').checked,
                // CHANGED: day/night and location settings
                useManualArcAngle: el('useManualArcAngle').checked,  // CHANGED
                useManualDayNight: el('useManualDayNight').checked,
                dayStartMinutes: toMinutes(el('dayStart').value),
                nightStartMinutes: toMinutes(el('nightStart').value),
                latitude: parseFloat(el('latitude').value),
                longitude: parseFloat(el('longitude').value)
            };
            try {
                let res = await fetch('/update', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify(data)
                });
                if (res.ok) {
                    status.innerText = 'All Settings Saved Successfully!';
                    fetchConfig();  // CHANGED: refresh today's times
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
