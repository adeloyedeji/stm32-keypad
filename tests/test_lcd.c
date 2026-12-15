/*
 * Host test of lcd.c: every byte sent to the PCF8574 backpack is fed into a
 * simulated HD44780 (4-bit interface, starting in an unknown/8-bit state),
 * then the simulated screen is compared with what was printed.
 * Also checks the timing rule that broke the first version: RS and the
 * data lines must already be stable in the write BEFORE E rises.
 */
#include <stdio.h>
#include <string.h>
#include "board.h"
#include "i2c.h"

/* ---------------- fake I2C + delays ---------------- */
static uint8_t  pcf_prev;               /* last value on the expander pins */
static int      setup_violations, writes;
static int      present = 1;

/* ---------------- HD44780 model ---------------- */
static int      dl8 = 1;                /* after power-on: 8-bit interface */
static int      half;                   /* 4-bit mode: 0 = expect high nibble */
static uint8_t  hi_nib, hi_rs;
static uint8_t  ddram[128], cgram[64];
static int      addr_ac, to_cgram, lines2;

static void exec(uint8_t v, int rs)
{
    if (rs) {
        if (to_cgram) cgram[addr_ac++ & 63] = v;
        else          ddram[addr_ac++ & 127] = v;
        return;
    }
    if (v & 0x80)      { addr_ac = v & 0x7F; to_cgram = 0; }
    else if (v & 0x40) { addr_ac = v & 0x3F; to_cgram = 1; }
    else if (v & 0x20) { dl8 = (v >> 4) & 1; lines2 = (v >> 3) & 1; half = 0; }
    else if (v == 0x01){ memset(ddram, ' ', sizeof ddram); addr_ac = 0; to_cgram = 0; }
    /* entry mode / display control: ignored */
}

/* E falling edge latches the bus (RS sampled at the rising edge). */
static uint8_t rs_at_rise;
static void pins(uint8_t v)
{
    int e_prev = pcf_prev & 0x04, e_now = v & 0x04;
    if (!e_prev && e_now) {
        /* RS (bit0) and DB4..7 must not change in the same write as E rises */
        if ((v & 0xF1) != (pcf_prev & 0xF1)) setup_violations++;
        rs_at_rise = v & 1;
    }
    if (e_prev && !e_now) {
        uint8_t nib = (uint8_t)(pcf_prev >> 4);
        if (dl8) {
            exec((uint8_t)(nib << 4), rs_at_rise);     /* DB0-3 read as 0 */
        } else if (!half) {
            hi_nib = nib; hi_rs = rs_at_rise; half = 1;
        } else {
            half = 0;
            exec((uint8_t)((hi_nib << 4) | nib), hi_rs);
        }
    }
    pcf_prev = v;
}

void i2c_init(i2c_bus_t b) { (void)b; }
int  i2c_probe(i2c_bus_t b, uint8_t a) { return present && b == I2C_BUS_LCD && a == 0x27; }
int  i2c_write(i2c_bus_t b, uint8_t a, const uint8_t *d, uint32_t n)
{
    if (!present || b != I2C_BUS_LCD || a != 0x27) return -1;
    for (uint32_t i = 0; i < n; i++) { pins(d[i]); writes++; }
    return 0;
}
void delay_ms(uint32_t ms) { (void)ms; }
void delay_us(uint32_t us) { (void)us; }

/* ---------------- checks ---------------- */
static int checks, failures;
static void row(int r, char *out)
{
    static const int base[4] = { 0x00, 0x40, 0x14, 0x54 };
    for (int i = 0; i < 20; i++) {
        uint8_t c = ddram[base[r] + i];
        out[i] = (c >= 32 && c < 127) ? (char)c : (c < 8 ? (char)('0' + c) : '?');
    }
    out[20] = 0;
}
static void expect_row(int r, const char *want)
{
    char got[21]; row(r, got);
    char w[21]; snprintf(w, sizeof w, "%-20s", want);
    checks++;
    if (strcmp(got, w)) { failures++; printf("FAIL row %d: |%s| expected |%s|\n", r, got, w); }
}

static void scenario(const char *name, int start_dl8, int start_half)
{
    printf("== %s ==\n", name);
    dl8 = start_dl8; half = start_half; hi_nib = 0xA;
    memset(ddram, '#', sizeof ddram);
    checks++;
    if (lcd_begin() != 0x27) { failures++; printf("FAIL lcd_begin\n"); return; }
    checks++;
    if (dl8 || !lines2) { failures++; printf("FAIL not in 4-bit / 2-line mode\n"); }
    lcd_line(0, "=== HW DETECTION ===");
    lcd_line(1, "MCU  F401RE 512KB");
    lcd_line(2, "LCD  20x4 I2C  0x27");
    lcd_line(3, "KPD  press a key...");
    expect_row(0, "=== HW DETECTION ===");
    expect_row(1, "MCU  F401RE 512KB");
    expect_row(2, "LCD  20x4 I2C  0x27");
    expect_row(3, "KPD  press a key...");
    lcd_line(2, "    * * 5 _ _ _");      /* partial redraw, like a key press */
    expect_row(2, "    * * 5 _ _ _");
    expect_row(3, "KPD  press a key...");
    checks++;
    if (memcmp(cgram + 8, "\x0E\x11\x11\x1F\x1B\x1B\x1F\x00", 8)) { failures++; printf("FAIL lock glyph\n"); }
}

int main(void)
{
    /* The controller can be in any state when the MCU resets: freshly
     * powered (8-bit), 4-bit waiting for a high nibble, or 4-bit halfway
     * through a byte (the garbled-screen state). Init must recover all. */
    scenario("power-on (8-bit mode)", 1, 0);
    scenario("after MCU reset, LCD in 4-bit mode", 0, 0);
    scenario("after MCU reset, LCD half a byte out of sync", 0, 1);

    checks++;
    if (setup_violations) {
        failures++;
        printf("FAIL %d writes change RS/data together with E rising\n", setup_violations);
    }
    printf("\n%d expander writes, %d setup violations\n", writes, setup_violations);
    printf("%d/%d checks passed\n", checks - failures, checks);
    return failures ? 1 : 0;
}
