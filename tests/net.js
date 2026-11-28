// Test harness: N emulated radios on one air (the bench engine in node), on one time base.
// WEB= points at emulator/web. Options:
//   seed: a number - every random choice (the bench's and the apps' rand32) repeats exactly
//   hears: (from, to) => bool, by name - who hears whom (default: everyone everyone), e.g. a relay
//          in the middle of two stations that do not hear each other
//   timing: 'fixed' - time moves only in the app's waits (delay_ms), not with its instructions: the
//          same behaviour gives the same times whatever the code's size (for golden runs)
const path = require('path'), fs0 = require('fs');
// the bench (UV-K1 app bench): WEB=..., else next to this repository (uvk1-app-bench/web), else the workspace's emulator/web
const WEB = process.env.WEB || [path.join(__dirname, '..', '..', 'uvk1-app-bench', 'web'), path.join(__dirname, '..', '..', '..', 'uvk1-app-bench', 'web'), path.join(__dirname, '..', '..', '..', 'emulator', 'web'),
  path.join(__dirname, '..', '..', '..', '..', 'emulator', 'web')].find((d) => fs0.existsSync(path.join(d, 'emu.js'))) || path.join(__dirname, '..', '..', '..', 'emulator', 'web');
for (const f of ['cpu.js', 'flash.js', 'emu.js', 'air.js']) require(path.join(WEB, f));
require(path.join(WEB, 'firmware.js'));
const fs = require('fs');
const { Radio, KEYS } = globalThis.RadioEmu; const { Flash, parseApp } = globalThis.ExtFlash; const { Air } = globalThis.VirtualAir;
function seeded(seed) {                                   // mulberry32
  let a = seed >>> 0;
  return () => { a = (a + 0x6D2B79F5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}
const random0 = Math.random;
function makeNet(appFile, calls, opts = {}) {
  Math.random = opts.seed !== undefined ? seeded(opts.seed) : random0;
  const appFiles = Array.isArray(appFile) ? appFile : calls.map(() => appFile);   // one app for all, or one each
  const radios = calls.map((call, k) => {
    const app = parseApp(new Uint8Array(fs.readFileSync(appFiles[k])));
    const flash = new Flash(); flash.install(app);
    const logs = [];
    const env = { flash, air: new Air(), timing: opts.timing || 'cycles', instrMs: 0, vfo: { rx: 43450000, power: 2 }, model: 'k5', callsign: call,
                  channels: [], listNames: [], txAllowed: () => true, log: (kind, t) => logs.push(`${(r.T / 1000).toFixed(2)} ${kind}: ${t}`) };
    const r = new Radio(globalThis.FW, env); r.name = call; r.logs = logs; r.launch(0);
    return r;
  });
  const hears = opts.hears || (() => true);
  radios.forEach((r) => { r.env.air.fsk = (p) => radios.forEach((o) => { if (o !== r && hears(r.name, o.name)) o.fskReceive(p, p.T + 20); }); });
  const all = (ms) => { const end = Math.max(...radios.map((r) => r.T)) + ms;
    while (radios.some((r) => r.T < end)) { const r = radios.reduce((a, b) => (a.T <= b.T ? a : b)); r.run(Math.min(end, r.T + 5), 1e7); } };
  const key = (r, k, ms = 100) => { r.key = KEYS[k]; all(ms); r.key = 19; all(120); };
  const ascii = (lcd) => { let o = ''; for (let y = 0; y < 64; y += 2) { let l = ''; for (let x = 0; x < 128; x++) { const a = (lcd[(y >> 3) * 128 + x] >> (y & 7)) & 1, b = (lcd[((y + 1) >> 3) * 128 + x] >> ((y + 1) & 7)) & 1; l += a && b ? '█' : a ? '▀' : b ? '▄' : ' '; } o += l.trimEnd() + '\n'; } return o; };
  return { radios, all, key, ascii };
}
module.exports = { makeNet };
module.exports.savePng = function (radios, file) {
  const fs = require('fs'), os = require('os'), tmp = path.join(os.tmpdir(), 'kchat_lcd.json');
  fs.writeFileSync(tmp, JSON.stringify(radios.map((r) => ({ name: r.name, lcd: Array.from(r.lcd) }))));
  require('child_process').execFileSync('python3', [path.join(__dirname, 'png.py'), tmp, file]);
};
