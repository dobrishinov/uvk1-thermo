# TS Cal

A tool for developers: it shows what the temperature sensor of the radio's
PY32F071 really reads, its factory calibration words, and logs its warm-up.
TS Cal is how the numbers behind Thermo were found: the calibration addresses,
and the warm-up model of the UV-K1 and the UV-K5 V3. Use it to check them on
your own radio. It only reads: it writes nothing anywhere, not even settings.

Build it with `tools/tscal/build.sh` (it uses `../../sdk`) and install
`TSCal.app` like Thermo.

## Pages

`MENU` goes to the next page, `EXIT` quits.

| Page | What it shows | Keys |
|---|---|---|
| TEMP | the chip temperature from the factory calibration (`TS_CAL1` at `0x1FFF3228`, taken at 25 °C; `TS_CAL2` at `0x1FFF3230`, shown both as an 85 °C and as a 105 °C point), the formula System Info uses, the calibration words and the raw readings | UP / DOWN scroll |
| LOG | the calibrated temperature (25 / 85 °C points) from the moment TS Cal was opened, one averaged point every 10, 30 or 60 s, 120 points, as a graph with the start value, the value now, the rise and T63 | `1` `2` `3` interval (20 / 60 / 120 min), `*` start again |
| DATA | the logged points as text: time, temperature, rise | UP / DOWN scroll |
| HEX | the system memory from `0x1FFF3000` to `0x1FFF33FF`, one 32-bit word per line | UP / DOWN scroll, `0`-`3` jump to `0x3000` / `3100` / `3200` / `3300` |

The log stops when its 120 points are full.

**T63** is the time the reading took to make 63 % of its rise so far. For a
warm-up with one time constant, that is the time constant.

## Measuring the warm-up of a radio

The warm-up model in Thermo was measured this way, on UV-K1 and UV-K5 V3
radios.

1. **Start cold.** Leave the radio switched off for at least two hours in a
   room whose temperature stays steady, so that the chip is at room
   temperature. Put a thermometer you trust next to it.
2. **Switch on and open TS Cal at once** (`F`, `7`, TS Cal, `MENU`), go to LOG
   (`MENU`) and choose the interval:
   - `1` (10 s, 20 minutes) for the fast part of the warm-up, the first few
     minutes;
   - `3` (60 s, 2 hours) for the whole warm-up and the slow part.
   The log starts when TS Cal opens, so every second before that is missing
   from the start of the curve.
3. **Leave it alone.** Do not press keys (the backlight warms the radio), do
   not transmit, keep it in still air, out of the sun. The screen saver can
   turn the backlight off; the log goes on.
4. **Read the result.** After the log is full, the LOG page gives the start
   value, the value now and the rise: the rise is the radio's total warm-up
   (about 8.8 °C for the UV-K1, 7.2 °C for the UV-K5 V3). Check that the room
   thermometer did not move; if it did, subtract its change from the rise.
5. **Find the two parts.** The DATA page lists every point (time, temperature,
   rise). Copy them into a spreadsheet and fit

   `T(t) = T0 + A1·(1 - e^(-t/τ1)) + A2·(1 - e^(-t/τ2))`

   The fast part (`A1`, `τ1`, about 78 s) is clear in a 10 s log; the slow part
   (`A2`, `τ2`, about 28 minutes) in a 60 s log. Thermo's values:

   | Radio | A1 | τ1 | A2 | τ2 |
   |---|---|---|---|---|
   | UV-K1 | 3.6 °C | 78 s | 5.2 °C | 28 min |
   | UV-K5 V3 | 1.8 °C | 78 s | 5.4 °C | 28 min |

   They are set in `thermo_app.c` (`heat_step`, `model_a2`, `K1_Q12`,
   `K2_Q18`). A third model, or a radio that warms differently, would go there.

## Checking the calibration words

The TEMP page shows `TS_CAL1` and `TS_CAL2` as read from system memory. On the
radios measured, `TS_CAL1` was 938 on both, and `TS_CAL2` 1126 on one and 1143
on another: the 25 °C points agree, the 85 °C points differ, which is why
Thermo reads its calibration from each chip instead of using fixed numbers.

The HEX page shows the whole calibration area. It is also where to look for
other factory values, for example a calibration of the reference voltage
`VREFINT`, which Thermo takes as exactly 1.2 V: if one is found there, Thermo's
absolute accuracy could improve without an offset.
