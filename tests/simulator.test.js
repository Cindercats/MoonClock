// Automated Test Suite for Moon Clock Core Algorithms

const assert = require('assert');

function calculateLEDIndices(hours, minutes, ledCount) {
    const hourFraction = (hours % 12) + (minutes / 60.0);
    const indexHour = Math.round((hourFraction / 12.0) * ledCount) % ledCount;
    const indexMinute = Math.round((minutes / 60.0) * ledCount) % ledCount;
    return { indexHour, indexMinute };
}

function calculateMoonPhase(epochDays) {
    const lunarCycleDays = 29.53058770576;
    const phase = (epochDays % lunarCycleDays) / lunarCycleDays;
    return phase < 0 ? phase + 1 : phase;
}

function calculateBrightness(timeFraction, brightnessDay, brightnessNight) {
    const dawn = 6.5;
    const dusk = 18.5;
    const transition = 1.0;
    if (timeFraction >= dusk && timeFraction < dusk + transition) {
        const progress = (timeFraction - dusk) / transition;
        return brightnessDay - (brightnessDay - brightnessNight) * progress;
    } else if (timeFraction >= dusk + transition || timeFraction < dawn - transition) {
        return brightnessNight;
    }
    return brightnessDay;
}

console.log('Running Moon Clock Unit Tests...');

const indicesAt12 = calculateLEDIndices(0, 0, 190);
assert.strictEqual(indicesAt12.indexHour, 0, 'Hour hand at 0:00 / 12:00 should be index 0');
console.log('[PASS] Test 1: LED index mapping at 12:00');

const indicesAt6 = calculateLEDIndices(6, 0, 190);
assert.strictEqual(indicesAt6.indexHour, 95, 'Hour hand at 06:00 should be index 95');
assert.strictEqual(indicesAt6.indexMinute, 0, 'Minute hand at 0 should be index 0');
console.log('[PASS] Test 2: LED index mapping at 06:00');

const phaseNew = calculateMoonPhase(0);
assert.ok(phaseNew >= 0 && phaseNew <= 1.0);
console.log('[PASS] Test 3: Moon phase bounds validation');

const dayBrightness = calculateBrightness(12.0, 1.0, 0.1);
assert.strictEqual(dayBrightness, 1.0);

const nightBrightness = calculateBrightness(3.0, 1.0, 0.1);
assert.strictEqual(nightBrightness, 0.1);
console.log('[PASS] Test 4: Brightness rules');

console.log('\nAll unit tests passed successfully!');
