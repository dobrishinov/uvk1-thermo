"""The annotated pictures in docs/ from screens.json (node tools/doc/capture.js first)."""
import json, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from annotate import annotate, screen
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..', '..')
S = json.load(open(os.path.join(HERE, 'screens.json')))
P = {
 'select': ('Thermo - the first start: which radio', [
   (14, 3, 'SELECT RADIO: asked once; the two radios warm up differently', 'L'),
   (22, 27, '1: UV-K1', 'L'), (22, 43, '2: UV-K5 V3 (changed later in SETUP with 0)', 'R')]),
 'settling': ('Thermo - the first ten minutes', [
   (9, 3, '1/3: the page of three (MENU: the next page)', 'L'),
   (64, 3, 'TEMP: its name', 'R'),
   (64, 11, 'SETTLING 4/10 MIN: the radio is still warming up fast; Thermo also checks for a warm or cold start', 'R'),
   (40, 26, 'The room temperature (shown from the start)', 'L')]),
 'temp': ('Thermo - the temperature', [
   (9, 3, '1/3: the page of three', 'L'),
   (64, 3, 'TEMP: the page\'s name', 'L'),
   (27, 30, 'The thermometer icon', 'L'),
   (64, 26, 'The room temperature: the chip\'s reading less the radio\'s own heat, smoothed over ~8 s, plus your offset', 'R'),
   (64, 39, 'The trend in degrees per hour (2- and 8-minute averages); = STABLE under 0.3 °C/h', 'R'),
   (12, 52, 'MIN: the lowest since the app started (* resets MIN and MAX)', 'L'),
   (86, 52, 'MAX: the highest', 'R')]),
 'warm': ('Thermo - a warm start', [
   (64, 11, 'WARM START +3.6C: the radio was switched on while still warm; this much is still taken off (gone under 1 °C)', 'R'),
   (64, 26, 'The room temperature, corrected', 'L')]),
 'cold': ('Thermo - a cold start', [
   (64, 11, 'COLD START -2.6C: switched on colder than the room (brought in from the cold)', 'R'),
   (64, 39, 'Rising: the radio is still catching up with the room', 'L')]),
 'graph': ('Thermo - the graph (10 s a point)', [
   (9, 3, '2/3, GRAPH: the page', 'L'),
   (20, 11, 'MAX: the highest point', 'L'),
   (110, 11, 'The span / the interval: 39 minutes of points every 10 s (20, 59 or 118 min at most)', 'R'),
   (60, 28, 'The graph: 118 points; the scale adapts to large swings', 'R'),
   (12, 52, 'MIN: the lowest point', 'L'),
   (100, 52, 'NOW: the temperature now', 'R')]),
 'graph30': ('Thermo - a longer interval', [
   (110, 11, '# (F) changes 10 / 30 / 60 s: a longer interval keeps the history (here 60 s); back to 10 s starts anew; * clears', 'R')]),
 'setup': ('Thermo - SETUP', [
   (9, 3, '3/3, SETUP: the page', 'L'),
   (20, 11, 'CHIP / HEAT: the sensor\'s own reading, and the warm-up heat taken off it', 'L'),
   (20, 19, 'ACTUAL TEMP: the temperature shown (CHIP + HEAT + OFFSET)', 'L'),
   (20, 27, 'OFFSET: your correction, -5.0 to +5.0 °C (UP / DOWN)', 'L'),
   (20, 35, 'MODEL: the radio, for the warm-up model (0 switches)', 'R'),
   (20, 43, 'UPTIME: minutes since the radio was switched on', 'R'),
   (110, 52, '1: °C / °F', 'R')]),
 'temp_f': ('Thermo - in °F', [
   (90, 24, '°F (1 on SETUP switches; saved)', 'R')]),
 'tscal': ('TS Cal - the measuring tool (tools/tscal)', [
   (20, 11, 'The temperature from the factory points at 25/85 and 25/105 °C, and from the system info', 'L'),
   (20, 27, 'CAL: the calibration words found', 'L'),
   (20, 43, 'VDD and the sensor\'s voltage', 'R')]),
}
os.makedirs(os.path.join(ROOT, 'docs'), exist_ok=True)
for key, (title, notes) in P.items():
    annotate(S[key], notes, os.path.join(ROOT, 'docs', key + '.png'), title)
screen(S['temp']).save(os.path.join(ROOT, 'docs', 'screen.png'))
print(len(P), 'pictures')
