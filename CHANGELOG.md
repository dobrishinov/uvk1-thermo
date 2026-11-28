# Changelog

## 1.1

- The status line: the page's number in a capsule at the left (`1/3`, `2/3`, `3/3`) and its name in a
  capsule in the middle (`TEMP`, `GRAPH`, `SETUP`); 1.0 had one capsule `1-TEMP`. The first start keeps
  `SELECT RADIO` at the left.
- Every capsule's text in its middle: 2 pixels each side (1.0 drew 2 at the left, 3 at the right).
- The manual: section 8, how to leave the radio in each situation (first power-on, already on, off and on
  while warm, switched off with Thermo open, reopened, after transmitting, from the cold, outdoors,
  charging, hours of logging); the README has the same as a table.
- Code 4036 of 4096 bytes (72 more). The measuring is unchanged.

## Documentation (with 1.0)

- The manual, English and Bulgarian (docs/MANUAL.md, MANUAL.bg.md); annotated pictures of every
  page; a test in the UV-K1 app bench (tests/test_thermo.js, golden screens); the picture tools
  (tools/doc). The app itself is unchanged.

## 1.0

The first public version.

- TEMP: the room temperature, smoothed over about 8 s, in °C or °F; trend in
  degrees per hour or STABLE; MIN / MAX (`*` resets them); SETTLING for the
  first 10 minutes, then the warm or cold start correction while it is 1 °C or
  more.
- GRAPH: 118 points every 10, 30 or 60 s (`#` changes the interval and keeps
  the history when it gets longer; `*` clears); the resolution adapts to large
  swings instead of clipping.
- SETUP: the sensor and the warm-up heat taken off, the temperature shown,
  offset (UP / DOWN), radio model (`0`), unit (`1`), uptime.
- Warm-up model of the UV-K1 and the UV-K5 V3 (two time constants) run from
  power-on; warm and cold start detection between minutes 3 and 10.
- 3964 of the 4096 bytes of the overlay used; the graph lives in the stack.

Before 1.0 the app went through seventeen development versions; the
measurements behind the warm-up model were made with TS Cal (tools/tscal).
