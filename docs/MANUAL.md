# Thermo - the manual

Thermo 1.1 for the Quansheng UV-K1 / UV-K5 V3 with the F4HWN firmware: the room temperature from
the sensor inside the radio's microcontroller, corrected for the radio's own warm-up.
([Български](MANUAL.bg.md))

**Contents:** 1. What it does · 2. Install and first start · 3. The pages · 4. Keys · 5. Settings
and what is saved · 6. How it works · 7. Accuracy and calibrating · 8. How to leave the radio ·
9. Limits · 10. Troubleshooting · 11. TS Cal · 12. Testing in the emulator · 13. Building

## 1. What it does

Every radio has a temperature sensor in its microcontroller (the PY32F071). It measures the chip,
and the chip sits inside a radio that warms itself up after power-on by about 7-9 °C. Thermo
reads the sensor, takes the radio's own heat off with a model measured on real radios, and shows
the **room temperature**: in big digits, with its trend, its lowest and highest values, and a graph
of up to two hours.

Thermo **transmits nothing** and writes nothing but its own settings.

## 2. Install and first start

1. Download `Thermo.app` from the Releases page; in UV Studio open Apps, connect the radio, install
   it from a local file.
2. On the radio: the Apps menu (`F`, then `7`), Thermo, `MENU`.
3. **The first time, it asks which radio it is in** - press `1` for the UV-K1 or `2` for the UV-K5
   V3 (the two warm up differently). It is saved; `0` on SETUP changes it later.

![Which radio](select.png)

4. **The first ten minutes** after the radio was switched on, the top line counts them
   (`SETTLING 4/10 MIN`). The temperature is shown from the start, but the radio is still warming
   up fast, and in these minutes Thermo checks whether it was switched on while still warm (or
   cold).

![Settling](settling.png)

For the best reading, switch the radio on and leave it alone (no keys, no transmitting) in still
air, out of the sun.

## 3. The pages

`MENU` goes to the next page: TEMP → GRAPH → SETUP → TEMP.

### 3.1 TEMP

![TEMP](temp.png)

| Part | Example | Meaning |
|---|---|---|
| top line | `1/3` `TEMP` | the page (1 of 3) and its name, in the middle |
| banner | `SETTLING 4/10 MIN`, `WARM START +3.6C`, `COLD START -2.6C` | the first ten minutes; a warm / cold start correction still in the reading (shown while it is 1 °C or more) |
| big digits | `22.1°C` | the room temperature: smoothed over about 8 s, with your offset |
| trend | `▲+0.4/H`, `▼-0.6/H`, `= STABLE` | the change in degrees per hour; STABLE under 0.3 °C an hour |
| `MIN` / `MAX` | `MIN 22.0` | the lowest / highest since the app started (`*` resets them) |

![A warm start](warm.png) ![A cold start](cold.png)

**A warm start**: the radio was switched off and on again while still warm; the model starts from
zero but the radio does not. Thermo measures the difference between minutes 3 and 10 and takes it
off; the banner shows how much is still in the reading. **A cold start**: the radio was colder
than the room (brought in from outside); the same, the other way.

### 3.2 GRAPH

![GRAPH](graph.png)

| Part | Example | Meaning |
|---|---|---|
| `MAX` | `MAX 23.3` | the highest point on the graph |
| span | `39M/10S` | the time the graph covers / the interval between points |
| the curve | | up to 118 points, each the average of its interval |
| `MIN` | `MIN 22.0` | the lowest point |
| `NOW` | `NOW 23.2C` | the temperature now |

`#` (the `F` key) changes the interval: 10 s (20 minutes on the screen), 30 s (59 minutes) or 60 s
(118 minutes). A longer interval keeps the history (points are merged); going back from 60 s to
10 s starts a new graph (there are no finer points). `*` clears the graph.

![A longer interval](graph30.png)

The points are kept in 0.05 °C steps; when the temperature moves too far for that (more than
about 6 °C), all the points switch to 0.1, 0.2 and then 0.4 °C steps instead of being clipped.

### 3.3 SETUP

![SETUP](setup.png)

| Item | Example | Meaning |
|---|---|---|
| `CHIP/HEAT` | `31.9/-8.6C` | the sensor's own reading, and the warm-up heat taken off it |
| `ACTUAL TEMP` | `23.3C` | the temperature shown: CHIP + HEAT + OFFSET |
| `OFFSET` | `+0.0C` | your correction, -5.0 to +5.0 °C in 0.1 °C steps (`UP` / `DOWN`, hold to repeat) |
| `MODEL` | `UV-K1` | the radio, for the warm-up model (`0` switches) |
| `UPTIME` | `99 MIN` | minutes since the radio was switched on |
| keys row | `UP/DN OFFSET  0 MODEL  1 C>F` | the keys of this page |

![°F](temp_f.png)

## 4. Keys

| Key | TEMP | GRAPH | SETUP |
|---|---|---|---|
| `MENU` | next page | next page | next page |
| `*` | reset MIN / MAX | clear the graph | |
| `#` (`F`) | | interval 10 / 30 / 60 s | |
| `UP` / `DOWN` | | | offset (hold to repeat) |
| `0` | | | radio model |
| `1` | | | °C / °F |
| `1` / `2` | (first start) the radio | | |
| `EXIT` | quit | quit | quit |

When the firmware's screen saver starts, Thermo stops drawing and goes on measuring; a key wakes
it.

## 5. Settings and what is saved

Saved (kept over a power-off): the **offset**, the **model**, the **unit** (°C / °F), the graph's
**interval**, and the warm-start correction found at the last power-on (used again if the app is
reopened and the reading still agrees with it). Not saved: MIN / MAX and the graph (they start
again when the app opens).

## 6. How it works

**The sensor.** The factory stores two readings of the sensor in system memory: `TS_CAL1` at 25 °C
(`0x1FFF3228`) and `TS_CAL2` at 85 °C (`0x1FFF3230`). Every second Thermo takes 16 readings of the
sensor and 16 of the internal reference (`VREFINT`, 1.2 V), works out what the sensor would read at
3.3 V (the factory calibration's voltage) and turns that into °C on the line through the two
points.

**The warm-up.** Measured on the radios (with TS Cal), the warm-up after switching on has two parts:

| Radio | fast part | slow part | total |
|---|---|---|---|
| UV-K1 | 3.6 °C, time constant 78 s | 5.2 °C, time constant 28 min | 8.8 °C |
| UV-K5 V3 | 1.8 °C, time constant 78 s | 5.4 °C, time constant 28 min | 7.2 °C |

Thermo runs this model **from the moment the radio was switched on** (the radio's uptime), not from
the moment the app opened, and takes it off the chip temperature - so the reading is right even when
the app is opened later. After about two hours the radio is at its working temperature and the
correction no longer changes.

**Warm and cold starts.** Between minutes 3 and 10 Thermo fits the readings to the slow part,
`y = c0 + c1·e^(-t/28 min)`: `c1` is how much heat the radio already had at power-on (limited to
±15 °C). Readings within a minute of a key press are left out (the backlight warms the radio). The
result is saved.

**The numbers.** The display is smoothed over about 8 s. The trend compares a 128-second and a
512-second average (384 s apart on a steady change), which gives the rate per hour. The graph's
points are averages over their interval. The offset is applied only when a temperature is shown,
so changing it never changes the stored history.

**Memory.** 4036 of the 4096 bytes of the overlay; the graph's 118 points live in the stack.

## 7. Accuracy and calibrating

The sensor and its factory calibration are good to about 1 °C; each microcontroller differs a
little. To match a thermometer you trust:

1. Leave the radio on, untouched, in still air next to the thermometer, out of the sun and away from
   your hands, for **at least 30 minutes**.
2. SETUP → `OFFSET` with `UP` / `DOWN` until `ACTUAL TEMP` matches the thermometer.

A key press lights the backlight, which warms the radio a little: read again a minute later.

## 8. How to leave the radio: situation by situation

The radio's own heat is the whole difficulty, so how you switch it on and where you leave it decides how
good the reading is. In every case: **still air, out of the sun, away from heat (a radiator, a laptop,
your hand, a pocket), no transmitting, no key presses you do not need.**

**1. Switched on after being off for a long time (2 hours or more, at the room's temperature).** The best
start. Open Thermo whenever you like. For 10 minutes the top line counts `SETTLING n/10 MIN`; the reading
is already close. Leave the radio alone in minutes 3-10: Thermo checks then whether the radio started warm
or cold (key presses within a minute are left out of that check, transmitting spoils it). After that
nothing shows on top and the reading is as good as it gets.

**2. The radio has been on for a while (in use, receiving), and you open Thermo now.** Right at once:
the warm-up model counts from the moment the radio was switched on, not from when the app opened. Only
MIN / MAX, the trend and the graph start from nothing (the trend after about 8 minutes). If you transmitted
in the last minutes, see 6.

**3. Switched off and on again while it was still warm** (a restart, a battery swap). The model starts from
zero but the radio does not: it reads high at first. Thermo measures the difference in minutes 3-10 and
shows `WARM START +x.xC`: that much is still taken off, and it fades (about half in 20 minutes). The banner
goes when less than 1 °C is left - with a warm radio, after up to about an hour. Keep the radio still and in
the same place in minutes 3-10; if the room's temperature changes in that window, the check can take it for
a warm or cold start. For the most exact reading: leave the radio off for 2 hours and start as in 1.

**4. Switched off with Thermo open.** At the next power-on the firmware brings Thermo back by itself. The
count starts again from that power-on: switched on soon after, it is a warm start (3); after 2 hours, a
normal start (1). Kept: the offset, the model, the unit, the graph's interval and the last warm-start
correction. Lost: MIN / MAX and the graph.

**5. Thermo left and opened again (EXIT, another app, back) without switching off.** The count goes on from
the power-on, so the reading is right at once. After minute 10 the warm-start correction found at this
power-on is used again if the reading still agrees with it (within 1.5 °C). MIN / MAX and the graph start
again. Left and opened again in minutes 3-10, the check starts again and may have too few readings.

**6. After transmitting.** The transmitter heats the radio: the reading is too high for some minutes.
Read before you transmit, or wait until the trend comes back down.

**7. Brought in from the cold (or from a hot car).** Thermo corrects the radio's own difference as a cold
(warm) start (`COLD START -x.xC`), but the radio's case still has to reach the room's temperature: the
trend rises (falls) meanwhile. Give it 30 minutes or more.

**8. Outdoors.** Shelter it from the wind and the sun: wind cools the radio faster than the model expects
(about 2 °C low was seen at 12 °C). In the sun the case heats far above the air.

**9. While charging.** Not measured: charging warms the radio, so expect a higher reading. For a good
reading, not on the charger.

**10. Watching a room for hours.** Leave Thermo open on GRAPH with 60 s points (118 minutes on the screen).
The firmware's screen saver may start: Thermo stops drawing and goes on measuring; a key wakes it (and
lights the screen: read a minute later).

| Situation | What to expect | What to do |
|---|---|---|
| Switched on after 2 h off | SETTLING 10 min; close from the start | nothing; no keys or TX in minutes 3-10 |
| Opened while the radio has been on | right at once | nothing (MIN/MAX and graph start empty) |
| Off and on while warm | WARM START, fading, gone within about an hour | leave it still in minutes 3-10, or wait 2 h off |
| Switched off with Thermo open | Thermo comes back by itself at power-on | as 1 or 3, by how long it was off |
| Left and opened again | right at once; the correction reused after minute 10 | nothing |
| After transmitting | too high for minutes | read before, or wait |
| From the cold / a hot car | COLD / WARM START, the trend moving | 30 min or more |
| Outdoors | low in wind, high in sun | shelter it |
| Charging | probably high (not measured) | read off the charger |
| Hours of logging | GRAPH 60 s, screen saver keeps measuring | leave it open |

## 9. Limits

- The model assumes the radio was only switched on since power-on: after transmitting it reads high
  until it cools.
- Wind or a draught cools the radio faster than the model expects: the reading comes out low.
- Below 25 °C the reading is extrapolated from the factory points (25 and 85 °C), and the reference
  is taken as exactly 1.2 V: a degree or two off is possible, mostly constant (the offset corrects
  it).
- If the room changes between minutes 3 and 10 after power-on, the warm-start check can mistake
  that for a warm or cold start.
- Reopening the app between minutes 3 and 10 of the same power-on starts the check again, which may
  then have too few readings to correct anything.
- In °F, a chip above 100 °F makes the `CHIP/HEAT` line reach its label.

## 10. Troubleshooting

| You see | Likely | Do |
|---|---|---|
| The reading is off by a constant amount | the chip's calibration | OFFSET (section 7) |
| It reads high after you talked | the radio warmed while transmitting | wait some minutes |
| WARM START that does not go | the room changed during minutes 3-10 | switch the radio off for 2 h, start again |
| It asks for the radio every time | the settings were not saved (a firmware issue) | report it |
| The wrong model chosen | SETUP → `0` | |

## 11. TS Cal

`tools/tscal/` is the tool the numbers come from: the calibration words, the sensor's raw readings,
and a log of the warm-up to measure your own radio. It only reads. See
[tools/tscal/README.md](../tools/tscal/README.md).

![TS Cal](tscal.png)

## 12. Testing in the emulator

The [UV-K1 app bench](https://github.com/dobrishinov/uvk1-app-bench) runs `Thermo.app` on the
real firmware; its **Sensors** tab models the room temperature, the radio's self-heating (UV-K1 /
UV-K5 V3 / none), noise, and "start as if on for N minutes" - every page can be tried there.

Scripts (Node.js; clone the bench next to this repository, or `WEB=<bench>/web`):

- `node tests/test_thermo.js` - every page in a modelled room (first start, settling, a warming room,
  a heater cycling on the graph, SETUP, °F, a warm and a cold start, TS Cal), screen by screen
  against `tests/golden-1.1.json`.
- `node tools/doc/capture.js` then `python3 tools/doc/make_pics.py` - the pictures in `docs/`.

## 13. Building

`arm-none-eabi-gcc` (13.2 tested), Python 3, bash: `./build.sh` writes `Thermo.app`,
`tools/tscal/build.sh` writes `TSCal.app`. The SDK is in `sdk/` (the build always gives the same
app); the folder also builds inside the firmware tree as `App/apps/thermo/`.
