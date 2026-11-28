// Thermo in the UV-K1 app bench: every page in a modelled room (the first start, settling, a steady
// and a warming room, a heater cycling on the graph, SETUP, °F, a warm and a cold start, TS Cal),
// compared screen by screen with tests/golden-1.1.json; no fault.
//   node tests/test_thermo.js            check
//   node tests/test_thermo.js record     write the golden file again (after a change you checked)
// (WEB=<bench>/web, else ../uvk1-app-bench/web next to this repository)
const path = require('path'), fs = require('fs'), { execFileSync } = require('child_process');
const ROOT0 = path.join(__dirname, '..');
for (const f of ['Thermo.app', 'tools/tscal/TSCal.app']) if (!fs.existsSync(path.join(ROOT0, f))) { console.log(`FAIL: ${f} not built (./build.sh, tools/tscal/build.sh)`); process.exit(1); }
const ROOT = ROOT0, GOLD = path.join(__dirname, 'golden-1.1.json'), OUT = path.join(__dirname, 'screens.tmp.json');
execFileSync(process.execPath, [path.join(ROOT, 'tools', 'doc', 'capture.js')], { env: { ...process.env, OUT }, stdio: 'ignore' });
const now = JSON.parse(fs.readFileSync(OUT)); fs.unlinkSync(OUT);
if (process.argv[2] === 'record') { fs.writeFileSync(GOLD, JSON.stringify(now)); console.log('-> tests/golden-1.1.json'); process.exit(0); }
const was = JSON.parse(fs.readFileSync(GOLD));
let fail = 0;
for (const k of Object.keys(was)) {
  const same = now[k] && now[k].length === was[k].length && now[k].every((b, i) => b === was[k][i]);
  console.log((same ? 'same ' : 'DIFF ') + k); if (!same) fail++;
}
console.log(fail ? fail + ' FAILED' : 'PASS');
process.exitCode = fail ? 1 : 0;
