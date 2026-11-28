# Thermo - hand-off

Everything needed to go on with Thermo (also in a new session).

## The person and the way of working

Georgi Dobrishinov (GitHub dobrishinov), licensed radio amateur. Talk in Bulgarian; code, product
text and docs in English (the manual also in Bulgarian). Pictures before a UI change; analysis
first when asked; changes after "давай". Memory is tight: say what a change costs.

## What it is

Thermo 1.1: the room temperature on a Quansheng UV-K1 / UV-K5 V3 with F4HWN (App API level 3+),
from the PY32F071's sensor with the factory calibration (TS_CAL1 25 °C at 0x1FFF3228, TS_CAL2 85 °C
at 0x1FFF3230) and VREFINT, minus the radio's warm-up (UV-K1 3.6 °C/78 s + 5.2 °C/28 min; UV-K5 V3
1.8 + 5.4), counted from power-on; a warm / cold start fitted between minutes 3 and 10. Pages TEMP,
GRAPH (118 points, 10/30/60 s), SETUP (offset, model, unit, uptime). 4036 of 4096 bytes (1.1: the page
number and name as two capsules on the status line). TS Cal
(tools/tscal) is the measuring tool.

## The repository (github.com/dobrishinov/uvk1-thermo)

| Path | What |
|---|---|
| `thermo_app.c`, `gen_assets.py`, `build.sh`, `app.ld`, `sdk/` | the app; `./build.sh` writes Thermo.app (always the same file) |
| `tools/tscal/` | TS Cal (`build.sh`, README) |
| `docs/MANUAL.md`, `MANUAL.bg.md` | the manual |
| `docs/*.png` | annotated pictures (screen.png: the plain TEMP page) |
| `tests/net.js`, `tests/test_thermo.js`, `tests/golden-1.1.json` | the test: every page in a modelled room, screen by screen |
| `tools/doc/capture.js`, `annotate.py`, `make_pics.py` | the bench screens and the pictures |
| `.github/workflows/build.yml` | builds both apps; tests against uvk1-app-bench |

The tests need the bench (`../uvk1-app-bench/web` next to the repository, the workspace's
`emulator/web`, or `WEB=`). In scripts the bench's sensor is `radio.env.sensor = (uptimeMs) =>
({ chip, noise })` and `radio.uptime0` (ms the radio was on before the app); `capture.js` models the
room, the case lag (10 min), the warm-up and a warm / cold start (fading with 28 min).

## Open items

1. Published: github.com/dobrishinov/uvk1-thermo (public), Release `v1.1` with `Thermo-1.1.app`
   and `TSCal-1.0.app`; the GitHub check (build + test against uvk1-app-bench) is green.
2. Test on a radio of each kind against a good thermometer (steady room, after 2 h; a warm start;
   outdoors; while charging, which is not measured yet).
3. Thermo's code is 4036 bytes and not padded to 4096. The F4HWN loader refused a 4008-byte app
   (the KChat suite pads its apps for that): if Thermo 1.1 is ever refused with "APP ERROR / REINSTALL
   APP", pad it as the suite does (`objcopy --pad-to=$((APP_VMA + 4096))` in build.sh).
4. Ideas: a draught / wind correction is not possible without another sensor; an hourly MIN/MAX
   log would need stack room.
