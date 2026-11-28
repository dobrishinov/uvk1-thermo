// Every Thermo screen, from the bench, with a modelled room: screens.json (LCD frames).
//   node tools/doc/capture.js   (build Thermo.app and tools/tscal/TSCal.app first)
const path = require('path');
const fs = require('fs');
const ROOT = path.join(__dirname, '..', '..');
const { makeNet } = require(path.join(ROOT, 'tests', 'net.js'));
const APP = path.join(ROOT, 'Thermo.app'), TSCAL = path.join(ROOT, 'tools', 'tscal', 'TSCal.app');
const S = {};
const snap = (r, n) => { S[n] = Array.from(r.lcd); };

// the radio's chip: the case follows the room (time constant 10 min), plus the radio's own warm-up
// (UV-K1: 3.6 °C / 78 s + 5.2 °C / 28 min; UV-K5 V3: 1.8 + 5.4), counted from power-on; a radio
// switched on while still warm (or cold) starts that much off, fading with the slow part
function sensor({ room, model = 'k1', warm = 0, noise = 0 }) {
  let caseT = null, last = null;
  const a1 = model === 'k5' ? 1.8 : 3.6, a2 = model === 'k5' ? 5.4 : 5.2;
  return (ms) => {
    const s = ms / 1000, amb = room(s);
    if (caseT === null) caseT = amb;
    else caseT += (amb - caseT) * (1 - Math.exp(-Math.max(0, s - last) / 600));
    last = s;
    // warm (or cold) at power-on: the difference fades with the slow constant (28 min)
    return { chip: caseT + a1 * (1 - Math.exp(-s / 78)) + a2 * (1 - Math.exp(-s / 1680)) + warm * Math.exp(-s / 1680), noise };
  };
}
function radio({ uptimeMin = 0, ...opt }) {
  const net = makeNet([APP], ['LZ1AA'], { seed: 1 });
  const [R] = net.radios;
  R.uptime0 = uptimeMin * 60000;
  R.env.sensor = sensor(opt);
  return { net, R };
}
const min = (n) => n * 60000;

// 1. the first start: which radio
{ const { net, R } = radio({ uptimeMin: 4, room: () => 22.3 }); net.all(1500); snap(R, 'select');
  net.key(R, '1'); net.all(5000); snap(R, 'settling'); }
// 2. a steady room after an hour, then slowly warming (+0.6 °C an hour): the trend
{ const { net, R } = radio({ uptimeMin: 60, room: (s) => 22.0 + Math.max(0, s - 3700) / 3600 * 0.9, noise: 0.3 });
  net.all(1500); net.key(R, '1'); net.all(min(14)); snap(R, 'temp');
  // a heater cycling for half an hour: the graph
  const r2 = (s) => 22.6 + 0.8 * Math.sin((s - 4500) / 600);
  R.env.sensor = sensor({ room: r2, noise: 0.3 }); net.all(min(25));
  net.key(R, 'MENU'); net.all(1000); snap(R, 'graph');
  net.key(R, 'F'); net.all(1000); snap(R, 'graph30');
  net.key(R, 'MENU'); net.all(1000); snap(R, 'setup');
  net.key(R, '1'); net.all(500); net.key(R, 'MENU'); net.all(1500); snap(R, 'temp_f');
  net.key(R, 'MENU'); net.key(R, 'MENU'); net.key(R, '1'); net.all(300); net.key(R, 'MENU'); net.all(1000); }
// 3. a warm start: switched off and on again while still 5 °C warmer than the room
{ const { net, R } = radio({ uptimeMin: 0, warm: 5, room: () => 21.5 }); net.all(1500); net.key(R, '1'); net.all(min(12)); snap(R, 'warm'); }
// 4. a cold start: brought in from the cold, 4 °C under the room
{ const { net, R } = radio({ uptimeMin: 0, warm: -4, room: () => 21.5 }); net.all(1500); net.key(R, '1'); net.all(min(12)); snap(R, 'cold'); }
// 5. TS Cal
if (fs.existsSync(TSCAL)) { const net = makeNet([TSCAL], ['LZ1AA'], { seed: 1 }); const [R] = net.radios; R.env.sensor = sensor({ room: () => 22.3 }); net.all(3000); snap(R, 'tscal'); }
fs.writeFileSync(process.env.OUT || path.join(__dirname, 'screens.json'), JSON.stringify(S));
console.log(Object.keys(S).join(' '));
