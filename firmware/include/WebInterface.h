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
        /* CHANGED: tabs, cards and small buttons */
        .card { background: #2a2a2a; padding: 10px; border-radius: 6px; margin-bottom: 10px; }
        .tabs { display: flex; gap: 4px; margin-bottom: 12px; }
        .tabs button { margin: 0; padding: 8px 2px; flex: 1; background: #2a2a2a; color: #aaa; font-size: 0.85em; }
        .tabs button.active { background: #0288d1; color: #fff; }
        .panel { display: none; }
        .panel.active { display: block; }
        .ctl { display: flex; align-items: center; }
        .test { width: auto; margin: 0 0 0 10px; padding: 4px 10px; background: #455a64; font-size: 0.8em; }
        .btnrow { display: flex; gap: 6px; margin: 8px 0; align-items: center; }
        .btnrow button { margin: 0; padding: 6px 10px; flex: 1; font-size: 0.85em; }
        .btnrow span { font-size: 0.8em; color: #888; }
        .savebar { position: sticky; bottom: 0; background: #1e1e1e; padding-top: 10px; }
        .savebar button { margin-top: 0; }
        .note { font-size: 0.7em; color: #888; }
    </style>
</head>
<body>
    <div class="container">
        <h2>Moon Clock Control</h2>
        <div id="versionDisplay" style="color:#888; font-size: 0.8em; margin-bottom: 15px;">Version 0.20.0</div>

        <!-- CHANGED: location at the top. It sets the time zone, summer time, dawn and dusk -->
        <div class="card">
            <h3>Location</h3>
            <div class="row"><label>Location:</label>
                <select id="city" onchange="pickCity()">
                    <option value="51.5,-0.1">London</option>
                    <option value="55.86,-4.25">Glasgow</option>
                    <option value="">Custom</option>
                </select>
            </div>
            <div class="row"><label>Search Town:</label><input type="text" id="search"></div>
            <div class="btnrow"><button onclick="searchTown()">Search</button></div>
            <div class="row"><select id="results" style="width:100%" onchange="pickResult()"></select></div>
            <details>
                <summary class="note">Coordinates</summary>
                <div class="row"><label>Latitude:</label><input type="number" id="latitude" step="0.01" oninput="matchCity()"></div>
                <div class="row"><label>Longitude:</label><input type="number" id="longitude" step="0.01" oninput="matchCity()"></div>
            </details>
            <div id="localTime" style="color:#888; margin-top:6px;"></div>
            <div class="note">Sets the local time, summer time, dawn and dusk. Save to apply. Search by <a href="https://open-meteo.com/" style="color:#888;">Open-Meteo.com</a></div>
        </div>

        <div class="tabs">
            <button class="active" id="tabbtn-clock" onclick="showTab('clock')">Clock</button>
            <button id="tabbtn-sky" onclick="showTab('sky')">Sky</button>
            <button id="tabbtn-effects" onclick="showTab('effects')">Effects</button>
            <button id="tabbtn-timer" onclick="showTab('timer')">Timer</button>
            <button id="tabbtn-wifi" onclick="showTab('wifi')">Wi-Fi</button>
        </div>

        <div class="panel active" id="tab-clock">
            <div class="card">
                <h3>Power</h3>
                <div id="powerState" style="color:#888;"></div>
                <button style="margin-top:5px" id="powerButton" onclick="togglePower()">Turn Off</button>
                <div class="row"><label>Use Operating Hours:</label><input type="checkbox" id="operatingEnabled"></div>
                <div class="row"><label>Switch On At:</label><input type="time" id="onTime"></div>
                <div class="row"><label>Switch Off At:</label><input type="time" id="offTime"></div>
                <div class="note">The button overrides the hours until the next switch time.</div>
            </div>

            <div class="card">
                <h3>Time & Testing</h3>
                <div class="row"><label>Manual Hour (0-23):</label><input type="number" id="testHour" min="0" max="23"></div>
                <div class="row"><label>Manual Minute (0-59):</label><input type="number" id="testMinute" min="0" max="59"></div>
                <div class="row"><label>Use Manual Time:</label><input type="checkbox" id="useManualTime"></div>
            </div>

            <div class="card">
                <h3>LED Ring & Colors</h3>
                <div class="row"><label>LED Count:</label><input type="number" id="ledCount"></div>
                <div class="row"><label>Hour Hand Color:</label><input type="color" id="colorHour"></div>
                <div class="row"><label>Minute Hand Color:</label><input type="color" id="colorMinute"></div>
                <div class="row"><label>Moon Color:</label><input type="color" id="colorMoon"></div>
            </div>

            <div class="card">
                <h3>Brightness & Visibility</h3>
                <div class="row"><label>Day Brightness:</label><input type="range" id="brightnessDay" min="0.1" max="1" step="0.05"></div>
                <div class="row"><label>Night Brightness:</label><input type="range" id="brightnessNight" min="0" max="0.5" step="0.02"></div>
                <div class="row"><label>Display Time (Test):</label><input type="checkbox" id="displayTime"></div>
            </div>
        </div>

        <div class="panel" id="tab-sky">
            <div class="card">
                <h3>Moon Phase</h3>
                <div id="liveAngle" style="color:#888;"></div>
                <div class="row"><label>Use Manual Arc Angle:</label><input type="checkbox" id="useManualArcAngle"></div>
                <div class="row"><label>Arc Center Angle (0-359):</label><input type="number" id="moonArcAngleOffset" min="0" max="359"></div>
                <div class="row"><label>Manual Phase (0-1):</label><input type="number" id="moonPhase" min="0" max="1" step="0.01"></div>
                <div class="row"><label>Use Manual Phase:</label><input type="checkbox" id="useManualMoonPhase"></div>
            </div>

            <div class="card">
                <h3>Day &amp; Night</h3>
                <div id="todayTimes" style="color:#888;"></div>
                <div class="note">Dawn and dusk are worked out for the location at the top of the page.</div>
                <div class="row"><label>Use Manual Times:</label><input type="checkbox" id="useManualDayNight"></div>
                <div class="row"><label>Day Starts:</label><input type="time" id="dayStart"></div>
                <div class="row"><label>Night Starts:</label><input type="time" id="nightStart"></div>
            </div>
        </div>

        <div class="panel" id="tab-effects">
            <div class="card">
                <h3>Night Sky</h3>
                <div class="row"><label>Twinkling Stars</label><span class="ctl"><input type="checkbox" id="starsEnabled"><button class="test" onclick="testEffect('stars')">Test</button></span></div>
                <div class="row"><label>Shooting Stars</label><span class="ctl"><input type="checkbox" id="shootingEnabled"><button class="test" onclick="testEffect('shooting')">Test</button></span></div>
                <div class="row"><label>Full Moon Shimmer</label><span class="ctl"><input type="checkbox" id="fullMoonEnabled"><button class="test" onclick="testEffect('fullmoon')">Test</button></span></div>
                <div class="row"><label>Sunrise &amp; Sunset Glow</label><span class="ctl"><input type="checkbox" id="glowEnabled"><button class="test" onclick="testEffect('glow')">Test</button></span></div>
            </div>

            <div class="card">
                <h3>Hourly Chime</h3>
                <div class="row"><label>Chime</label><span class="ctl"><input type="checkbox" id="chimeEnabled"><button class="test" onclick="testEffect('chime')">Test</button></span></div>
                <div class="row"><label>First Chime Hour (0-23):</label><input type="number" id="chimeFromHour" min="0" max="23"></div>
                <div class="row"><label>Last Chime Hour (0-23):</label><input type="number" id="chimeToHour" min="0" max="23"></div>
            </div>

            <div class="card">
                <h3>Special Dates</h3>
                <div class="row"><label>Special Dates</label><span class="ctl"><input type="checkbox" id="datesEnabled"><button class="test" onclick="testEffect('dates')">Test</button></span></div>
                <div class="note">Christmas and New Year are built in. The year is ignored.</div>
                <div id="dateRows"></div>
                <div class="btnrow"><span>Test:</span><button onclick="testEffect('xmas')">Christmas</button><button onclick="testEffect('newyear')">New Year</button></div>
            </div>

            <div class="card">
                <h3>Rain Ripple</h3>
                <div class="row"><label>Rain Ripple</label><span class="ctl"><input type="checkbox" id="rainEnabled"><button class="test" onclick="testEffect('rain')">Test</button></span></div>
                <div id="rainInfo" style="color:#888;"></div>
                <div class="row"><label>Play at rain chance (%):</label><input type="number" id="rainThreshold" min="0" max="100"></div>
                <div class="row"><label>Repeat every (minutes, 1-60):</label><input type="number" id="rainEveryMinutes" min="1" max="60"></div>
                <div class="row"><label>Lasts (seconds, 3-30):</label><input type="number" id="rainSeconds" min="3" max="30"></div>
                <div class="note">Weather data by <a href="https://open-meteo.com/" style="color:#888;">Open-Meteo.com</a></div>
            </div>
        </div>

        <div class="panel" id="tab-timer">
            <div class="card">
                <h3>Timer</h3>
                <div class="row"><label>Timer (minutes):</label><input type="number" id="timerMinutes" min="1" max="180" value="5"></div>
                <div id="timerLeft" style="color:#888;"></div>
                <div class="btnrow">
                    <button onclick="startTimer(el('timerMinutes').value)">Start</button>
                    <button onclick="startTimer(0)">Cancel</button>
                    <button style="background:#455a64" onclick="testEffect('timer')">Test</button>
                </div>
            </div>
        </div>

        <div class="panel" id="tab-wifi">
            <div class="card">
                <h3>Wi-Fi</h3>
                <div class="row"><label>Network Name:</label><input type="text" id="wifiSsid" maxlength="63"></div>
                <div class="row"><label>Password:</label><input type="password" id="wifiPassword" maxlength="63"></div>
                <button style="margin-top:0" onclick="saveWifi()">Save Wi-Fi &amp; Restart</button>
            </div>

            <div class="card">
                <h3>Factory Reset</h3>
                <div class="note">Erases the Wi-Fi details and every setting. The clock restarts and creates the MoonClock_Setup network again.</div>
                <button style="background:#c62828" onclick="factoryReset()">Reset to Factory Defaults</button>
            </div>
        </div>

        <div class="savebar">
            <button onclick="saveSettings()">Save All Settings</button>
            <div id="status" style="margin-top: 10px; text-align: center; color: #4caf50;"></div>
        </div>
    </div>
    <script>
        // CHANGED: tabs, remembering the last one used
        function showTab(name) {
            for (const p of document.querySelectorAll('.panel')) p.classList.toggle('active', p.id === 'tab-' + name);
            for (const b of document.querySelectorAll('.tabs button')) b.classList.toggle('active', b.id === 'tabbtn-' + name);
            try { localStorage.setItem('moonclockTab', name); } catch(e) {}
        }
        try {
            const last = localStorage.getItem('moonclockTab');
            if (last && document.getElementById('tab-' + last)) showTab(last);
        } catch(e) {}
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
        async function testEffect(effect) {
            try {
                const res = await fetch('/demo?effect=' + effect, { method: 'POST' });
                el('status').innerText = res.ok ? 'Testing...' : 'Test failed';
            } catch(e) { el('status').innerText = 'Error: ' + e; }
        }
        async function startTimer(minutes) {
            try {
                await fetch('/timer?minutes=' + (parseInt(minutes) || 0), { method: 'POST' });
                showTimer();
            } catch(e) { el('status').innerText = 'Error: ' + e; }
        }
        async function showTimer() {
            try {
                const left = (await (await fetch('/timer')).json()).remaining;
                el('timerLeft').innerText = left ? 'Time left: ' + Math.floor(left / 60) + ':' + String(left % 60).padStart(2, '0') : '';
            } catch(e) { el('timerLeft').innerText = ''; }
        }
        setInterval(showTimer, 1000);
        // CHANGED: six rows of date and colour
        for (let i = 0; i < 6; i++) {
            el('dateRows').insertAdjacentHTML('beforeend',
                '<div class="row"><input type="date" id="date' + i + '"><input type="color" id="dateColour' + i + '" value="#ff00ff"></div>');
        }
        const two = n => String(n).padStart(2, '0');
        function showDates(dates) {
            dates.forEach((d, i) => {
                // 2028 is a leap year, so 29 February can be shown
                el('date' + i).value = d.m ? '2028-' + two(d.m) + '-' + two(d.d) : '';
                if (d.c) el('dateColour' + i).value = d.c.toLowerCase();
            });
        }
        function readDates() {
            return [0, 1, 2, 3, 4, 5].map(i => {
                const parts = el('date' + i).value.split('-');
                return { m: Number(parts[1] || 0), d: Number(parts[2] || 0), c: el('dateColour' + i).value };
            });
        }
        async function factoryReset() {
            if (!confirm('Erase the Wi-Fi details and ALL settings? This cannot be undone.')) return;
            try {
                await fetch('/reset', { method: 'POST' });
                el('status').innerText = 'Reset. Join the MoonClock_Setup network and open 192.168.4.1';
            } catch(e) { el('status').innerText = 'Error: ' + e; }
        }
        async function saveWifi() {
            const wifiSsid = el('wifiSsid').value;
            if (!wifiSsid) { el('status').innerText = 'Enter a network name first'; return; }
            try {
                const res = await fetch('/update', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ wifiSsid, wifiPassword: el('wifiPassword').value })
                });
                el('status').innerText = res.ok ? 'Saved. The clock is restarting.' : 'Failed to save';
            } catch(e) { el('status').innerText = 'Error: ' + e; }
        }
        let clockIsOn = true;
        function showPower(on) {
            clockIsOn = on;
            el('powerState').innerText = on ? 'The clock is on' : 'The clock is off';
            el('powerButton').innerText = on ? 'Turn Off' : 'Turn On';
        }
        async function togglePower() {
            try {
                await fetch('/power?state=' + (clockIsOn ? 'off' : 'on'), { method: 'POST' });
                setTimeout(refreshPower, 1500);
            } catch(e) { el('status').innerText = 'Error: ' + e; }
        }
        async function refreshPower() {
            try { showPower((await (await fetch('/power')).json()).on); } catch(e) {}
        }
        setInterval(refreshPower, 3000);
        function showLocal(data) {
            const off = data.utcOffsetMinutes, abs = Math.abs(off);
            el('localTime').innerText = 'Local time there: ' + data.localTime + ' (UTC' + (off < 0 ? '-' : '+') +
                Math.floor(abs / 60) + (abs % 60 ? ':' + String(abs % 60).padStart(2, '0') : '') + ')';
            showToday(data);
        }
        async function refreshLocal() {
            try { showLocal(await (await fetch('/config')).json()); } catch(e) {}
        }
        function showToday(data) {
            el('todayTimes').innerText = 'Today: day from ' + toText(data.todayDayStart) + ', night from ' + toText(data.todayNightStart);
        }

        async function fetchConfig() {
            try {
                let res = await fetch('/config');
                let data = await res.json();
                document.getElementById('testHour').value = data.testHour;
                document.getElementById('testMinute').value = data.testMinute;
                document.getElementById('useManualTime').checked = data.useManualTime;
                document.getElementById('moonArcAngleOffset').value = data.moonArcAngleOffset;
                document.getElementById('moonPhase').value = data.moonPhase;
                document.getElementById('useManualMoonPhase').checked = data.useManualMoonPhase;
                document.getElementById('ledCount').value = data.ledCount;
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
                el('starsEnabled').checked = data.starsEnabled;  // CHANGED
                el('shootingEnabled').checked = data.shootingEnabled;  // CHANGED
                el('chimeEnabled').checked = data.chimeEnabled;  // CHANGED
                el('chimeFromHour').value = data.chimeFromHour;
                el('glowEnabled').checked = data.glowEnabled;  // CHANGED
                el('datesEnabled').checked = data.datesEnabled;  // CHANGED
                showDates(data.dates);
                showLocal(data);  // CHANGED
                showPower(data.clockOn);  // CHANGED
                el('operatingEnabled').checked = data.operatingEnabled;
                el('onTime').value = toText(data.onMinutes);
                el('offTime').value = toText(data.offMinutes);
                el('wifiSsid').value = data.wifiSsid;  // CHANGED
                el('rainEnabled').checked = data.rainEnabled;  // CHANGED
                el('rainThreshold').value = data.rainThreshold;
                el('rainEveryMinutes').value = data.rainEveryMinutes;
                el('rainSeconds').value = data.rainSeconds;
                el('rainInfo').innerText = data.rainChance < 0 ? 'Forecast not available yet'
                    : 'Chance of rain in the next 3 hours: ' + data.rainChance + '%';
                el('fullMoonEnabled').checked = data.fullMoonEnabled;  // CHANGED
                el('chimeToHour').value = data.chimeToHour;
                // CHANGED: live moon angle
                el('useManualArcAngle').checked = data.useManualArcAngle;
                el('liveAngle').innerText = 'Live moon angle now: ' + data.liveArcAngle + ' degrees';
            } catch(e) { console.error('Error fetching config:', e); }
        }
        async function saveSettings() {
            let status = document.getElementById('status');
            status.innerText = 'Saving...';
            let data = {
                testHour: parseInt(document.getElementById('testHour').value),
                testMinute: parseInt(document.getElementById('testMinute').value),
                useManualTime: document.getElementById('useManualTime').checked,
                moonArcAngleOffset: parseFloat(document.getElementById('moonArcAngleOffset').value),
                moonPhase: parseFloat(document.getElementById('moonPhase').value),
                useManualMoonPhase: document.getElementById('useManualMoonPhase').checked,
                ledCount: parseInt(document.getElementById('ledCount').value),
                colorHour: document.getElementById('colorHour').value,
                colorMinute: document.getElementById('colorMinute').value,
                colorMoon: document.getElementById('colorMoon').value,
                brightnessDay: parseFloat(document.getElementById('brightnessDay').value),
                brightnessNight: parseFloat(document.getElementById('brightnessNight').value),
                displayTime: document.getElementById('displayTime').checked,
                // CHANGED: day/night and location settings
                shootingEnabled: el('shootingEnabled').checked,  // CHANGED
                chimeEnabled: el('chimeEnabled').checked,  // CHANGED
                chimeFromHour: parseInt(el('chimeFromHour').value),
                chimeToHour: parseInt(el('chimeToHour').value),
                glowEnabled: el('glowEnabled').checked,  // CHANGED
                fullMoonEnabled: el('fullMoonEnabled').checked,  // CHANGED
                datesEnabled: el('datesEnabled').checked,  // CHANGED
                dates: readDates(),
                rainEnabled: el('rainEnabled').checked,  // CHANGED
                rainThreshold: parseInt(el('rainThreshold').value),
                rainEveryMinutes: parseInt(el('rainEveryMinutes').value),
                rainSeconds: parseInt(el('rainSeconds').value),
                operatingEnabled: el('operatingEnabled').checked,  // CHANGED
                onMinutes: toMinutes(el('onTime').value),
                offMinutes: toMinutes(el('offTime').value),
                starsEnabled: el('starsEnabled').checked,  // CHANGED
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
                    setTimeout(refreshLocal, 6000);  // the time zone is looked up after saving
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
