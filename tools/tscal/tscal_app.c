/* Copyright 2026 Georgi Dobrishinov
 * Licensed under the Apache License, Version 2.0 (see LICENSE). */
/* TS Cal 1.0 - PY32F071 temperature sensor explorer for F4HWN overlay apps.
 *
 * Page 1 TEMP : factory-calibrated temperature (TS_CAL1 @ 0x1FFF3228 taken at
 *               25 C, TS_CAL2 @ 0x1FFF3230 at 85 C or 105 C - both shown),
 *               the System Info formula, the calibration words and the raw
 *               readings (scroll for all of them).
 * Page 2 LOG  : the calibrated temperature (25/85) logged from app start,
 *               one averaged point per 10/30/60 s (keys 1/2/3, * restarts),
 *               120 points, as a graph with start, now, rise and T63 (time
 *               to 63 % of the rise = thermal time constant).
 * Page 3 DATA : the logged points as text: time, temperature, rise.
 * Page 4 HEX  : raw dump of 0x1FFF3000-0x1FFF33FF, one 32-bit word per line.
 *
 * Keys: MENU next page, UP/DOWN scroll, 0-3 jump to 0x3000/3100/3200/3300
 * in the hex page, EXIT quit.  Read-only: nothing is written anywhere.
 */
#include <stdint.h>
#include <stdbool.h>
#include "app_api.h"                     /* sdk/ here, App/apps/ in the firmware tree */

#define ADC1_ADDRESS      0x40012400u
#define ADC_SR_EOC        (1u << 1)
#define ADC_CR2_EXTTRIG   (1u << 20)
#define ADC_CR2_SWSTART   (1u << 22)
#define ADC_CR2_TSVREFE   (1u << 23)
#define ADC_CHANNEL_MASK  0x1Fu
#define ADC_CHANNEL_TEMP  16u
#define ADC_CHANNEL_VREF  17u
#define ADC_SMP_16_17     (0x3Fu << 18)   /* SMPR2: ch16/ch17 -> longest */
#define SAMPLES           16u

#define INFO_BASE         0x1FFF3000u
#define INFO_WORDS        256u            /* 0x1FFF3000 .. 0x1FFF33FF */
#define TS_CAL1_ADDR      0x1FFF3228u
#define TS_CAL2_ADDR      0x1FFF3230u
#define TS_CAL_MIRROR     0x180u          /* complemented copy at +0x180 */
#define TS_CAL1_TEMP      25

#define LINES             7u
#define LIVE_ROWS         9u
#define INPUT_TICK_MS     15u
#define NAV_REPEAT_DELAY_MS 300u
#define NAV_REPEAT_MS     90u

enum { PAGE_LIVE = 0, PAGE_LOG = 1, PAGE_DATA = 2, PAGE_HEX = 3, PAGE_COUNT = 4 };
#define LOG_MAX 120u
#define GRAPH_X 4u
#define GRAPH_TOP 10
#define GRAPH_H 36


struct globals {
    const app_api_t *api;
    uint32_t sum_ts, sum_vr;
    uint32_t vdd_mv, ts_mv_x10, ts33_x10;
    int32_t  t_sys_x10, t_ds_x10;
    bool     valid;
    uint16_t cal1, cal2;
    uint8_t  cal_state;   /* 0 invalid, 1 ok, 2 ok but no mirror copy */
    int32_t  t85_x10, t105_x10;
    uint8_t  page;
    uint16_t top[PAGE_COUNT];
    int16_t  log[LOG_MAX];
    uint8_t  log_n;
    bool     log_full;
    uint8_t  log_iv;          /* seconds per point */
    uint8_t  log_sec;
    uint16_t acc_n;
    int32_t  acc_sum;
    uint32_t elapsed_s;
    bool     running, dirty, suspended;
};
static struct globals g;
#define A (g.api)

extern char __app_bss_start[], __app_bss_end[];

/* ---- arithmetic through the resident helpers (no '/' or '%' in this file) */
static uint32_t udiv(uint32_t n, uint32_t d) { return (uint32_t)A->uidivmod(n, d); }
static int32_t  sdiv(int32_t n, int32_t d)   { return (int32_t)(uint32_t)A->idivmod(n, d); }

static int32_t sdiv_round(int32_t n, int32_t d)
{
    return n >= 0 ? sdiv(n + (d >> 1), d) : -sdiv(-n + (d >> 1), d);
}

/* ---- factory calibration -------------------------------------------------- */
static uint8_t cal_word(uint32_t addr, uint16_t *value)
{
    const uint32_t w = *(const volatile uint32_t *)addr;
    const uint32_t m = *(const volatile uint32_t *)(addr + TS_CAL_MIRROR);
    const uint16_t v = (uint16_t)w;
    if ((w >> 16) != 0u || v < 500u || v > 2000u)
        return 0u;
    *value = v;
    return (m == (((uint32_t)(uint16_t)~v << 16) | v)) ? 1u : 2u;
}

static void load_cal(void)
{
    const uint8_t a = cal_word(TS_CAL1_ADDR, &g.cal1);
    const uint8_t b = cal_word(TS_CAL2_ADDR, &g.cal2);
    if (a == 0u || b == 0u || g.cal2 <= g.cal1 + 50u)
        g.cal_state = 0u;
    else
        g.cal_state = (a == 1u && b == 1u) ? 1u : 2u;
}

static int32_t cal_temp_x10(int32_t t_high)
{
    const int32_t d = (int32_t)g.ts33_x10 - (int32_t)g.cal1 * 10;
    return TS_CAL1_TEMP * 10 +
           sdiv_round(d * (t_high - TS_CAL1_TEMP), (int32_t)(g.cal2 - g.cal1));
}

/* ---- text formatting --------------------------------------------------- */
__attribute__((noinline))
static char *put_u32(char *o, uint32_t v) { o = A->append_u32(o, v); *o = '\0'; return o; }

static char *put_str(char *o, const char *s)
{
    while (*s) *o++ = *s++;
    *o = '\0';
    return o;
}

static char *put_pad(char *o, uint32_t v, uint8_t width)
{
    uint8_t digits = 1u;
    for (uint32_t t = v; t >= 10u; t = udiv(t, 10u)) digits++;
    while (digits++ < width) *o++ = ' ';
    return put_u32(o, v);
}

static char *put_hex(char *o, uint32_t v, uint8_t digits)
{
    while (digits--) {
        const uint8_t d = (uint8_t)((v >> (digits * 4u)) & 0xFu);
        *o++ = (char)(d < 10u ? (uint8_t)('0' + d) : (uint8_t)('A' + d - 10u));
    }
    *o = '\0';
    return o;
}

static char *put_x10(char *o, int32_t v)
{
    if (v < 0) { *o++ = '-'; v = -v; }
    const uint64_t qr = A->uidivmod((uint32_t)v, 10u);
    o = put_u32(o, (uint32_t)qr);
    *o++ = '.';
    *o++ = (char)('0' + (uint32_t)(qr >> 32));
    *o = '\0';
    return o;
}

/* ---- ADC ----------------------------------------------------------------- */
static bool adc_read(volatile uint32_t *adc, uint8_t channel, uint16_t *s)
{
    adc[14] = (adc[14] & ~ADC_CHANNEL_MASK) | channel;   /* SQR3 */
    adc[0] = ~ADC_SR_EOC;
    adc[2] |= ADC_CR2_SWSTART | ADC_CR2_EXTTRIG;
    uint16_t timeout = 0xFFFFu;
    while ((adc[0] & ADC_SR_EOC) == 0u && --timeout != 0u)
        ;
    if (timeout == 0u)
        return false;
    *s = (uint16_t)(adc[20] & 0x0FFFu);                  /* DR */
    return true;
}

static void sample(void)
{
    volatile uint32_t *const adc = (volatile uint32_t *)ADC1_ADDRESS;
    const uint32_t cr2 = adc[2], smpr2 = adc[4], sqr3 = adc[14];
    uint16_t s = 0u;
    bool ok = true;

    adc[2] = cr2 | ADC_CR2_TSVREFE;
    adc[4] = (smpr2 & ~ADC_SMP_16_17) | ADC_SMP_16_17;
    A->delay_ms(1u);

    ok &= adc_read(adc, ADC_CHANNEL_TEMP, &s);   /* discard first readings */
    ok &= adc_read(adc, ADC_CHANNEL_VREF, &s);
    g.sum_ts = g.sum_vr = 0u;
    for (uint8_t i = 0u; i < SAMPLES; i++) {
        ok &= adc_read(adc, ADC_CHANNEL_TEMP, &s); g.sum_ts += s;
        ok &= adc_read(adc, ADC_CHANNEL_VREF, &s); g.sum_vr += s;
    }

    adc[14] = sqr3;
    adc[4] = smpr2;
    adc[2] = cr2;

    g.valid = ok && g.sum_vr != 0u;
    if (!g.valid)
        return;

    /* VREFINT assumed 1200 mV, as in System Info */
    g.vdd_mv    = udiv(4095u * 1200u * SAMPLES + (g.sum_vr >> 1), g.sum_vr);
    g.ts_mv_x10 = udiv(g.sum_ts * 12000u + (g.sum_vr >> 1), g.sum_vr);
    /* counts the sensor would give with VDDA = 3.3 V, x10 */
    g.ts33_x10  = udiv(g.ts_mv_x10 * 4095u + 1650u, 3300u);
    /* System Info formula: 760 mV = 30 C, 2.5 mV/C */
    g.t_sys_x10 = 300 + sdiv(((int32_t)g.ts_mv_x10 - 7600) * 4, 10);
    /* datasheet typical: 760 mV = 25 C */
    g.t_ds_x10  = g.t_sys_x10 - 50;
    if (g.cal_state) {
        g.t85_x10  = cal_temp_x10(85);
        g.t105_x10 = cal_temp_x10(105);
    }
}

/* ---- factory info area scan ---------------------------------------------- */

/* ---- logging ------------------------------------------------------------- */
static int32_t now_temp(void)
{
    return (g.valid && g.cal_state) ? g.t85_x10 : g.t_sys_x10;
}

static void log_push(int32_t v)
{
    if (g.log_n < LOG_MAX) g.log[g.log_n++] = (int16_t)v;
    if (g.log_n >= LOG_MAX) g.log_full = true;
}

static void log_reset(uint8_t interval)
{
    g.log_iv = interval;
    g.log_n = 0u; g.log_full = false;
    g.log_sec = 0u; g.acc_n = 0u; g.acc_sum = 0; g.elapsed_s = 0u;
    log_push(now_temp());
}

static void log_tick(void)
{
    if (g.log_full || !g.valid)
        return;
    g.elapsed_s++;
    g.acc_sum += now_temp();
    g.acc_n++;
    if (++g.log_sec >= g.log_iv) {
        log_push(sdiv_round(g.acc_sum, (int32_t)g.acc_n));
        g.acc_sum = 0; g.acc_n = 0u; g.log_sec = 0u;
    }
}

/* minutes x10 to reach 63.2 % of the rise so far, -1 if not meaningful */
static int32_t log_t63(int32_t delta)
{
    if (g.log_n < 3u || (delta < 5 && delta > -5))
        return -1;
    const int32_t target = g.log[0] + sdiv_round(delta * 632, 1000);
    for (uint8_t i = 1u; i < g.log_n; i++) {
        if (delta > 0 ? g.log[i] >= target : g.log[i] <= target)
            return (int32_t)udiv((uint32_t)i * g.log_iv + 3u, 6u);
    }
    return -1;
}

static void plot(uint8_t x, int32_t y)
{
    A->fb[y >> 3][x] |= (uint8_t)(1u << (y & 7));
}

static void draw_log(char *text)
{
    int32_t lo = g.log[0], hi = g.log[0];
    for (uint8_t i = 1u; i < g.log_n; i++) {
        if (g.log[i] < lo) lo = g.log[i];
        if (g.log[i] > hi) hi = g.log[i];
    }
    if (hi - lo < 20) {                       /* at least 2.0 C tall */
        const int32_t mid = (hi + lo) >> 1;
        lo = mid - 10; hi = mid + 10;
    }
    const int32_t span = hi - lo;

    /* axis and a dotted line at the start temperature */
    for (int32_t y = GRAPH_TOP - 1; y <= GRAPH_TOP + GRAPH_H + 1; y++)
        plot(2u, y);
    const int32_t y0 = GRAPH_TOP + GRAPH_H - sdiv((g.log[0] - lo) * GRAPH_H, span);
    for (uint8_t x = GRAPH_X; x < GRAPH_X + LOG_MAX; x += 4u)
        plot(x, y0);

    int32_t prev = y0;
    for (uint8_t i = 0u; i < g.log_n; i++) {
        const int32_t y = GRAPH_TOP + GRAPH_H - sdiv((g.log[i] - lo) * GRAPH_H, span);
        int32_t a = prev < y ? prev : y, b = prev < y ? y : prev;
        if (i == 0u) a = b = y;
        for (; a <= b; a++)
            plot((uint8_t)(GRAPH_X + i), a);
        prev = y;
    }

    const int32_t now = now_temp();
    const int32_t delta = now - g.log[0];
    char *o = put_str(text, "START ");
    o = put_x10(o, g.log[0]);
    o = put_str(o, " D");
    if (delta >= 0) *o++ = '+';
    put_x10(o, delta);
    A->print_normal(text, 2u, 0u, 0u);

    o = put_str(text, "NOW ");
    o = put_x10(o, now);
    o = put_str(o, " T63 ");
    const int32_t t63 = log_t63(delta);
    if (t63 < 0) put_str(o, "--");
    else { o = put_x10(o, t63); put_str(o, "M"); }
    A->print_normal(text, 2u, 0u, 6u);
}

/* ---- drawing ------------------------------------------------------------- */
static uint16_t page_rows(void)
{
    if (g.page == PAGE_LIVE) return LIVE_ROWS;
    if (g.page == PAGE_LOG) return 1u;
    if (g.page == PAGE_DATA) return g.log_n;
    return INFO_WORDS;
}

static void draw_status(void)
{
    static const char *const titles[PAGE_COUNT] = { "1 TEMP V4", "", "3 DATA", "4 HEX 1FFF3XXX" };
    char buf[24];
    const char *t = titles[g.page];
    if (g.page == PAGE_LOG) {
        char *o = put_str(buf, "2 LOG ");
        o = put_u32(o, g.log_iv);
        o = put_str(o, "S ");
        o = put_u32(o, udiv(g.elapsed_s, 60u));
        o = put_str(o, "M");
        if (g.log_full) put_str(o, " FULL");
        t = buf;
    }
    uint8_t len = 0u;
    while (t[len]) len++;
    A->status_clear();
    A->print_inverse(t, 2u, 0u, true, true, (uint8_t)(2u + len * 4u));
    A->draw_battery();
    A->blit_status();
}

static char *put_temp(char *o, const char *label, int32_t t_x10, bool ok)
{
    o = put_str(o, label);
    if (!ok)
        return put_str(o, "  ---");
    if (t_x10 > -100 && t_x10 < 1000) *o++ = ' ';
    if (t_x10 >= 0 && t_x10 < 100) *o++ = ' ';
    o = put_x10(o, t_x10);
    return put_str(o, "C");
}

static void line_live(char *o, uint8_t row)
{
    const bool cal = g.valid && g.cal_state != 0u;
    if (!g.valid && row == 0u) { put_str(o, "ADC ERROR"); return; }
    switch (row) {
    case 0: put_temp(o, "T 25/85   ", g.t85_x10, cal); break;
    case 1: put_temp(o, "T 25/105  ", g.t105_x10, cal); break;
    case 2: put_temp(o, "T SYSINFO ", g.t_sys_x10, g.valid); break;
    case 3:
        if (g.cal_state == 0u) { put_str(o, "CAL NOT FOUND"); break; }
        o = put_str(o, "CAL ");
        o = put_pad(o, g.cal1, 5u);
        o = put_pad(o, g.cal2, 5u);
        if (g.cal_state == 2u) put_str(o, " ?");
        break;
    case 4: o = put_str(o, "TS@3V3   "); put_x10(o, (int32_t)g.ts33_x10); break;
    case 5: o = put_str(o, "VDD      "); o = put_pad(o, g.vdd_mv, 5u); put_str(o, "MV"); break;
    case 6: o = put_str(o, "TS MV    "); put_x10(o, (int32_t)g.ts_mv_x10); break;
    case 7: o = put_str(o, "TS RAW    "); put_pad(o, g.sum_ts >> 4, 5u); break;
    default: o = put_str(o, "VREF RAW  "); put_pad(o, g.sum_vr >> 4, 5u); break;
    }
}

static void line_data(char *o, uint16_t row)
{
    const uint32_t t = (uint32_t)row * g.log_iv;
    const uint64_t ms = A->uidivmod(t, 60u);
    o = put_pad(o, (uint32_t)ms, 2u);
    *o++ = ':';
    const uint32_t sec = (uint32_t)(ms >> 32);
    *o++ = (char)('0' + udiv(sec, 10u));
    *o++ = (char)('0' + sec - udiv(sec, 10u) * 10u);
    o = put_temp(o, " ", g.log[row], true);
    o = put_str(o, " ");
    const int32_t d = g.log[row] - g.log[0];
    if (d >= 0) *o++ = '+';
    put_x10(o, d);
}

static void line_hex(char *o, uint16_t row)
{
    const uint32_t addr = INFO_BASE + (uint32_t)row * 4u;
    o = put_hex(o, addr & 0xFFFFu, 4u);
    *o++ = ' ';
    o = put_hex(o, *(const volatile uint32_t *)addr, 8u);
}

static void draw(void)
{
    char text[24];
    draw_status();
    A->display_clear();
    if (g.page == PAGE_LOG) {
        draw_log(text);
        A->blit_full();
        return;
    }
    const uint16_t rows = page_rows();
    for (uint8_t line = 0u; line < LINES; line++) {
        const uint16_t row = g.top[g.page] + line;
        if (row >= rows)
            break;
        text[0] = '\0';
        if (g.page == PAGE_LIVE)      line_live(text, (uint8_t)row);
        else if (g.page == PAGE_DATA) line_data(text, row);
        else                          line_hex(text, row);
        A->print_normal(text, 2u, 0u, line);
    }
    A->blit_full();
}

static void scroll(int8_t dir)
{
    const uint16_t rows = page_rows();
    const int32_t max = rows > LINES ? (int32_t)(rows - LINES) : 0;
    int32_t t = (int32_t)g.top[g.page] + dir;
    if (t < 0) t = 0;
    if (t > max) t = max;
    if ((uint16_t)t != g.top[g.page]) { g.top[g.page] = (uint16_t)t; g.dirty = true; }
}

static void jump(uint8_t digit)
{
    if (g.page == PAGE_LOG) {
        if (digit >= 1u && digit <= 3u) {
            static const uint8_t iv[3] = { 10u, 30u, 60u };
            log_reset(iv[digit - 1u]);
            g.dirty = true;
        }
        return;
    }
    if (g.page != PAGE_HEX || digit > 3u)
        return;
    g.top[PAGE_HEX] = (uint16_t)(digit * 64u);
    if (g.top[PAGE_HEX] > INFO_WORDS - LINES)
        g.top[PAGE_HEX] = INFO_WORDS - LINES;
    g.dirty = true;
}

__attribute__((section(".text.entry"), used))
void app_main(const app_api_t *api)
{
    for (volatile char *p = __app_bss_start; p < __app_bss_end; p++)
        *p = 0;
    A = api;

    load_cal();
    sample();
    log_reset(30u);
    g.running = true;
    g.dirty = true;
    A->backlight_on();

    uint8_t previous = APP_KEY_INVALID;
    uint32_t last_s = A->ticks_ms();
    uint16_t repeat_ms = 0u;
    while (g.running) {
        const uint8_t key = A->get_key();
        if (key == APP_KEY_SAVER) {
            previous = APP_KEY_INVALID; repeat_ms = 0u; g.suspended = true;
        } else if (key == APP_KEY_WAKE) {
            previous = APP_KEY_INVALID; repeat_ms = 0u; g.suspended = false;
            sample(); g.dirty = true;
        } else if (key == APP_KEY_INVALID) {
            previous = key; repeat_ms = 0u;
        } else if (key != previous) {
            const int8_t dir = (key == APP_KEY_DOWN) - (key == APP_KEY_UP);
            A->backlight_on();
            if (key == APP_KEY_EXIT)
                g.running = false;
            else if (key == APP_KEY_MENU) {
                g.page = (uint8_t)(g.page + 1u >= PAGE_COUNT ? 0u : g.page + 1u);
                g.dirty = true;
            } else if (dir != 0)
                scroll(dir);
            else if (key <= APP_KEY_9)
                jump(key);
            else if (key == APP_KEY_STAR && g.page == PAGE_LOG) {
                log_reset(g.log_iv);
                g.dirty = true;
            }
            previous = key;
            repeat_ms = dir != 0 ? NAV_REPEAT_DELAY_MS : 0u;
        } else {
            const int8_t dir = (key == APP_KEY_DOWN) - (key == APP_KEY_UP);
            if (dir != 0) {
                if (repeat_ms > INPUT_TICK_MS) repeat_ms -= INPUT_TICK_MS;
                else { A->backlight_on(); scroll(dir); repeat_ms = NAV_REPEAT_MS; }
            }
        }

        if (!g.suspended && g.dirty) { draw(); g.dirty = false; }

        A->delay_ms(INPUT_TICK_MS);
        const uint32_t now_ms = A->ticks_ms();
        if (now_ms - last_s >= 1000u) {          /* once per second, saver too */
            last_s = (now_ms - last_s >= 2000u) ? now_ms : last_s + 1000u;
            A->battery_sample();
            sample();
            log_tick();
            if (!g.suspended) {
                if (g.page != PAGE_HEX) g.dirty = true;
                else draw_status();
            }
        }
        A->backlight_update();
    }
}
