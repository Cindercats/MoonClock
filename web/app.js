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
        '<div class="dateitem"><div class="row"><input type="date" id="date' + i + '"><input type="color" id="dateColour' + i + '" value="#ff00ff"></div>' +
        '<div class="dateyear"><label><input type="checkbox" id="dateEvery' + i + '" checked onchange="everyYearChanged(' + i + ')"> Every year</label>' +
        '<span id="dateYearBox' + i + '" class="off">20<input type="text" id="dateYear' + i + '" inputmode="numeric" maxlength="2" disabled oninput="this.value = this.value.replace(/[^0-9]/g, \'\')"></span></div></div>');
}
// Every year ticked: the two-digit year is greyed out. Unticked: it starts as this year
function everyYearChanged(i) {
    const every = el('dateEvery' + i).checked, box = el('dateYear' + i);
    box.disabled = every;
    el('dateYearBox' + i).classList.toggle('off', every);
    if (!every && !box.value) box.value = String(new Date().getFullYear() % 100).padStart(2, '0');
}
const two = n => String(n).padStart(2, '0');
function showDates(dates) {
    dates.forEach((d, i) => {
        // 2028 is a leap year, so 29 February can be shown
        el('date' + i).value = d.m ? '2028-' + two(d.m) + '-' + two(d.d) : '';
        if (d.c) el('dateColour' + i).value = d.c.toLowerCase();
        el('dateEvery' + i).checked = !d.y;
        el('dateYear' + i).value = d.y ? two(d.y - 2000) : '';
        everyYearChanged(i);
    });
}
function readDates() {
    return [0, 1, 2, 3, 4, 5].map(i => {
        const parts = el('date' + i).value.split('-');
        const yy = el('dateYear' + i).value;
        // the year is 20 and two digits; left blank it means every year
        const y = !el('dateEvery' + i).checked && yy !== '' ? 2000 + Number(yy) : 0;
        return { m: Number(parts[1] || 0), d: Number(parts[2] || 0), c: el('dateColour' + i).value, y };
    });
}
async function factoryReset() {
    const out = el('resetStatus');
    if (!el('resetPassword').value) { out.innerText = 'Enter the update password'; return; }
    if (!confirm('Erase the Wi-Fi details and ALL settings? This cannot be undone.')) return;
    try {
        const res = await fetch('/reset', { method: 'POST', headers: { 'X-Update-Password': el('resetPassword').value } });
        const reply = await res.json().catch(() => ({}));
        out.innerText = res.ok ? 'Reset. Join the MoonClock_Setup network and open 192.168.4.1'
                               : (reply.message || 'The clock was not reset');
        if (res.ok) el('resetPassword').value = '';
    } catch(e) { out.innerText = 'Error: ' + e; }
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
        el('paganEnabled').checked = data.paganEnabled;
        showFirmware(data);
        el('paganInfo').innerText = (data.paganNext ? 'Next: ' + data.paganNext : 'Waiting for the time...') + '. Dates: ' + data.paganSource;
        el('rainThreshold').value = data.rainThreshold;
        el('rainEveryMinutes').value = data.rainEveryMinutes;
        el('rainSeconds').value = data.rainSeconds;
        el('snowEnabled').checked = data.snowEnabled;
        el('snowThreshold').value = data.snowThreshold;
        el('snowInfo').innerText = data.snowChance < 0 ? 'Forecast not available yet'
            : data.snowChance === 0 ? 'No snow forecast in the next 3 hours'
            : 'Chance of snow in the next 3 hours: ' + data.snowChance + '%';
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
        paganEnabled: el('paganEnabled').checked,
        rainThreshold: parseInt(el('rainThreshold').value),
        rainEveryMinutes: parseInt(el('rainEveryMinutes').value),
        rainSeconds: parseInt(el('rainSeconds').value),
        snowEnabled: el('snowEnabled').checked,
        snowThreshold: parseInt(el('snowThreshold').value),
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

// Wireless firmware update
let updatePasswordIsSet = false;
function showFirmware(data) {
    el('fwVersion').innerText = 'Program version: ' + data.firmwareVersion;
    updatePasswordIsSet = !!data.updatePasswordSet;
    el('fwCurrentRow').style.display = updatePasswordIsSet ? '' : 'none';
    el('fwPwSummary').innerText = updatePasswordIsSet ? 'Change the update password' : 'Set the update password (needed before updating)';
}
async function setUpdatePassword() {
    const out = el('fwPwStatus');
    if (el('fwNew').value !== el('fwNew2').value) { out.innerText = 'The two new passwords are different'; return; }
    try {
        const res = await fetch('/updatepw', {
            method: 'POST',
            headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
            body: new URLSearchParams({ current: el('fwCurrent').value, new: el('fwNew').value })
        });
        const reply = await res.json().catch(() => ({}));
        out.innerText = res.ok ? 'Password saved' : (reply.message || 'Could not save the password');
        if (res.ok) {
            for (const id of ['fwCurrent', 'fwNew', 'fwNew2']) el(id).value = '';
            updatePasswordIsSet = true;
            showFirmware({ firmwareVersion: el('fwVersion').innerText.replace('Program version: ', ''), updatePasswordSet: true });
        }
    } catch(e) { out.innerText = 'Error: ' + e; }
}
function uploadFirmware() {
    const out = el('fwStatus'), file = el('fwFile').files[0], button = el('fwButton'), bar = el('fwProgress');
    if (!file) { out.innerText = 'Choose the update file first'; return; }
    if (!/\.bin$/i.test(file.name)) { out.innerText = 'The update file ends in .bin'; return; }
    if (!el('fwPassword').value) { out.innerText = 'Enter the update password'; return; }
    const form = new FormData();
    form.append('firmware', file, file.name);
    const xhr = new XMLHttpRequest();
    xhr.open('POST', '/firmware');
    xhr.setRequestHeader('X-Update-Password', el('fwPassword').value);
    xhr.upload.onprogress = e => {
        if (e.lengthComputable) { bar.value = Math.round(100 * e.loaded / e.total); out.innerText = 'Sending... ' + bar.value + '%'; }
    };
    const finish = text => { out.innerText = text; button.disabled = false; bar.style.display = 'none'; };
    xhr.onload = () => {
        let reply = {};
        try { reply = JSON.parse(xhr.responseText); } catch(e) {}
        if (xhr.status === 200) { out.innerText = 'Installed. The clock is restarting...'; waitForClock(); }
        else finish(reply.message || 'The update failed (' + xhr.status + ')');
    };
    xhr.onerror = () => finish('The connection to the clock was lost. Try again');
    button.disabled = true;
    bar.value = 0;
    bar.style.display = 'block';
    out.innerText = 'Sending...';
    xhr.send(form);
}
// After an update, wait for the clock to come back and then reload the page
async function waitForClock() {
    await new Promise(r => setTimeout(r, 6000));
    for (let i = 0; i < 30; i++) {
        try {
            const data = await (await fetch('/config', { cache: 'no-store' })).json();
            el('fwStatus').innerText = 'Done. The clock is now running version ' + data.firmwareVersion + '.';
            setTimeout(() => location.reload(), 2500);
            return;
        } catch(e) { await new Promise(r => setTimeout(r, 2000)); }
    }
    el('fwStatus').innerText = 'The clock has not answered yet. Reload this page in a minute.';
    el('fwButton').disabled = false;
}
