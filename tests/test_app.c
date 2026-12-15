/*
 * Host-side test of app.c with a fake board: a 20x4 screen buffer, a fake
 * clock, a fake I2C LCD that can be "unplugged", and injected key presses.
 * Run with:  make test
 */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "board.h"
#include "app.h"
#include "config.h"
#include "oled.h"
#include "i2c.h"

/* ---------------- fake board ---------------- */
static uint32_t now_ms;
static char     screen[LCD_ROWS][LCD_COLS + 1];
static int      cx, cy;
static char     next_key;
static int      fault_col;        /* 0 = no fault, 1..4 = stuck column */
static int      lcd_present = 1;
static int      lcd_begin_calls;
static int      reset_called;
static int      led, backlight = 1;
static jmp_buf  reset_jmp;

uint32_t millis(void) { return now_ms; }
void delay_ms(uint32_t ms) { now_ms += ms; }
void delay_us(uint32_t us) { (void)us; }
uint8_t lcd_begin(void) { lcd_begin_calls++; return lcd_present ? 0x27 : 0; }
uint8_t lcd_address(void) { return lcd_present ? 0x27 : 0; }
uint16_t lcd_errors(void) { return 0; }

/* fake OLED: remembers power state and the text drawn since the last clear */
static int  oled_present = 1, oled_on = -1, oled_flushes;
static char oled_txt[256];
static int oled_diags, oled_begins;
static uint8_t oled_found;
uint8_t oled_begin(void)   { oled_begins++; oled_on = 0; oled_found = oled_present ? 0x3C : 0; return oled_found; }
void oled_diagnose(char *out, unsigned n) { oled_diags++; snprintf(out, n, "[oled] diag\n"); }
uint32_t i2c_get_hz(i2c_bus_t b) { (void)b; return 400000u; }
uint8_t oled_address(void) { return oled_found; }
void oled_power(int on)    { oled_on = on; }
void oled_clear(void)      { oled_txt[0] = 0; }
void oled_text(int x, int page, const char *s, int scale)
{
    (void)x; (void)page; (void)scale;
    strncat(oled_txt, s, sizeof oled_txt - strlen(oled_txt) - 2);
    strcat(oled_txt, "|");
}
int  oled_text_width(const char *s, int scale) { return (int)strlen(s) * 6 * scale - scale; }
void oled_hline(int x0, int x1, int y) { (void)x0; (void)x1; (void)y; }
void oled_flush(void) { oled_flushes++; }
void lcd_backlight(int on) { backlight = on; }
void lcd_clear(void)
{
    memset(screen, ' ', sizeof screen);
    for (int r = 0; r < LCD_ROWS; r++) screen[r][LCD_COLS] = 0;
}
void lcd_set_cursor(uint8_t c, uint8_t r) { cx = c; cy = r; }
void lcd_putc(char c) { if (cx < LCD_COLS) screen[cy][cx++] = c; }
void lcd_print(const char *s) { while (*s) lcd_putc(*s++); }
void lcd_line(uint8_t row, const char *s)
{
    lcd_set_cursor(0, row);
    int n = 0;
    while (*s && n < LCD_COLS) { lcd_putc(*s++); n++; }
    if (*s) { printf("FAIL line %d too long: \"%s...\"\n", row, s); }
    while (n++ < LCD_COLS) lcd_putc(' ');
}
void keypad_init(void) {}
void keypad_poll(void) {}
char keypad_get_event(void) { char k = next_key; next_key = 0; return k; }
int keypad_check_lines(char *msg)
{
    if (fault_col) { sprintf(msg, "Col C%d stuck LOW", fault_col); return 1; }
    msg[0] = 0; return 0;
}
void keypad_last_pos(uint8_t *r, uint8_t *c) { *r = 2; *c = 2; }
uint16_t mcu_dev_id(void) { return 0x433; }
uint16_t mcu_flash_kb(void) { return 512; }
void led_set(int on) { led = on; }
void system_reset(void) { reset_called = 1; longjmp(reset_jmp, 1); }
void log_str(const char *s) { (void)s; }

/* ---------------- helpers ---------------- */
static int failures, checks;

static void row_text(int row, char *out)
{
    for (int i = 0; i < LCD_COLS; i++) {
        char c = screen[row][i];
        switch (c) {
        case GLYPH_LOCK:   c = 'L'; break;
        case GLYPH_UNLOCK: c = 'U'; break;
        case GLYPH_CHECK:  c = 'v'; break;
        case GLYPH_CROSS:  c = 'x'; break;
        case GLYPH_BLOCK:  c = '#'; break;
        default: break;
        }
        out[i] = c;
    }
    out[LCD_COLS] = 0;
}

static void dump(const char *label)
{
    char t[LCD_COLS + 1];
    for (int r = 0; r < LCD_ROWS; r++) {
        row_text(r, t);
        printf("  %-22s |%s|\n", r == 0 ? label : "", t);
    }
}

static void run(uint32_t ms) { for (uint32_t i = 0; i < ms; i++) { now_ms++; app_tick(); } }
static void press(char k) { next_key = k; app_tick(); }
static void type(const char *s) { while (*s) { press(*s++); run(100); } }

static void expect(int row, const char *want, const char *what)
{
    char got[LCD_COLS + 1];
    row_text(row, got);
    checks++;
    if (strncmp(got, want, strlen(want)) != 0) {
        failures++;
        printf("FAIL %s: row %d is |%s|, expected |%s...|\n", what, row, got, want);
    }
}

static void check(int cond, const char *what)
{
    checks++;
    if (!cond) { failures++; printf("FAIL %s\n", what); }
}

static void boot_to_prompt(void)
{
    lcd_clear();
    app_init();
    run(6000);
    press('5');
    run(2100);
    expect(0, "L SECURE ACCESS  1/3", "prompt after boot");
}

int main(void)
{
    printf("== LCD search (display unplugged at power-up) ==\n");
    lcd_present = 0;
    lcd_clear();
    app_init();
    run(3500);
    check(lcd_begin_calls >= 3, "retries the I2C search every second");
    expect(0, "                    ", "nothing drawn without an LCD");
    lcd_present = 1;
    run(1000);
    expect(0, "  HARDWARE  DETECT", "splash once LCD appears");

    printf("== hardware detection view ==\n");
    run(900);  dump("splash");
    expect(2, "##########", "progress bar");
    run(1000); dump("MCU");
    expect(0, "=== HW DETECTION ===", "title");
    expect(1, "MCU  F401RE 512KB  v", "mcu line");
    run(800);  dump("LCD");
    expect(2, "LCD 0x27  OLED 0x3Cv", "lcd + oled line");
    check(oled_on == 0, "OLED off during detection");

    fault_col = 2;
    run(1000); dump("keypad fault");
    expect(0, "!! KEYPAD  FAULT !!", "fault title");
    expect(3, "KPD Col C2 stuck LOW", "fault detail");
    fault_col = 0;
    run(900);  dump("waiting for keypad");
    expect(0, "=== HW DETECTION ===", "title restored after fault");
    expect(3, "KPD  press a key", "waiting");
    run(20000);
    expect(3, "KPD  press a key", "keeps waiting without a key");
    press('5'); dump("keypad found");
    expect(0, "=== HW CHECK: OK ===", "all ok");
    expect(3, "KPD  4x4 key5 R2C2 v", "keypad line");
    run(2100); dump("prompt");
    expect(0, "L SECURE ACCESS  1/3", "prompt");
    expect(1, "Enter 6-digit PIN:", "prompt line 1");
    expect(3, "*=Delete   #=Clear", "prompt help");
    check(oled_on == 0, "OLED off at the PIN prompt");

    printf("== reveal then mask ==\n");
    press('7'); dump("typed 7");
    expect(2, "    7 _ _ _ _ _", "char revealed");
    run(APP_REVEAL_MS + 5);
    expect(2, "    * _ _ _ _ _", "char masked");
    press('B'); run(50);
    expect(2, "    * B _ _ _ _", "second char revealed");
    press('C');
    expect(2, "    * * C _ _ _", "new key masks previous at once");
    press('*');
    expect(2, "    * * _ _ _ _", "delete");
    press('#');
    expect(2, "    _ _ _ _ _ _", "clear");

    printf("== correct PIN ==\n");
    type(APP_PIN);
    expect(2, "    * * * * * B", "last char shown before verify");
    run(APP_REVEAL_MS);
    expect(2, "    Verifying...", "verify");
    run(700);  dump("granted");
    expect(0, "v ACCESS GRANTED", "granted");
    check(led == 1, "LED on when unlocked");
    check(oled_on == 1, "OLED on after the correct PIN");
    check(strstr(oled_txt, "SYSTEM UPTIME|") != NULL, "OLED title");
    run(1600); dump("home A");
    expect(0, "U HOME      UNLOCKED", "home");
    expect(2, "LCD 0x27    KPD 4x4", "home status");
    {
        char want[16];
        uint32_t up = now_ms / 1000u;
        snprintf(want, sizeof want, "%02u:%02u|", (unsigned)(up / 3600) % 24, (unsigned)(up / 60) % 60);
        check(strstr(oled_txt, want) != NULL, "OLED big HH:MM");
    }
    int f0 = oled_flushes;
    run(3000);
    expect(1, "Uptime    00:00:0", "uptime ticking");
    check(oled_flushes - f0 >= 3, "OLED refreshed every second");
    check(strstr(oled_txt, "OPEN FOR 00:00:0") != NULL, "OLED unlocked-for line");
    printf("  OLED text: %s\n", oled_txt);
    press('B'); dump("home B");
    expect(1, "MCU STM32F401 ID433", "page B");
    expect(2, "Flash 512K  16MHz", "page B flash");
    press('C'); dump("home C");
    press('D');
    expect(0, "L SECURE ACCESS  1/3", "lock with D");
    check(oled_on == 0, "OLED off again after D");

    printf("== wrong PINs -> restart ==\n");
    for (int attempt = 1; attempt <= 3; attempt++) {
        type("000000");
        run(APP_REVEAL_MS + 700);
        if (attempt < 3) {
            if (attempt == 1) dump("wrong");
            expect(0, "x WRONG PIN", "wrong pin");
            expect(2, attempt == 1 ? "   2 tries left" : "   1 try left", "tries left");
            run(1900);
            char want[LCD_COLS + 1];
            snprintf(want, sizeof want, "L SECURE ACCESS  %d/3", attempt + 1);
            expect(0, want, "attempt counter");
        }
    }
    dump("lockout");
    expect(0, "!! TOO MANY TRIES !!", "lockout");
    expect(2, "  Restarting in 5", "countdown");
    if (setjmp(reset_jmp) == 0) {
        run(2000);
        expect(2, "  Restarting in 3", "countdown runs");
        run(10000);
    }
    check(reset_called, "system_reset() requested after 3 wrong PINs");
    check(oled_on == 0, "OLED stayed off through wrong PINs and lockout");

    printf("== after reset: correct PIN on 2nd try ==\n");
    reset_called = 0;
    boot_to_prompt();
    type("1234AA"); run(APP_REVEAL_MS + 700);
    expect(0, "x WRONG PIN", "one wrong");
    run(1900);
    type(APP_PIN); run(APP_REVEAL_MS + 700);
    expect(0, "v ACCESS GRANTED", "granted on second try");
    check(backlight == 1, "backlight left on");

    printf("== no OLED fitted ==\n");
    oled_present = 0; oled_diags = 0; oled_begins = 0;
    boot_to_prompt();
    check(oled_diags >= 1, "diagnosis logged when OLED missing");
    int b0 = oled_begins;
    run(6000);
    check(oled_begins - b0 >= 2, "OLED search retried every 2 s");
    type(APP_PIN); run(APP_REVEAL_MS + 700);
    expect(0, "v ACCESS GRANTED", "works without OLED");
    run(2000);
    printf("== OLED plugged in while unlocked ==\n");
    oled_present = 1;
    run(2500);
    check(oled_on == 1, "late OLED found and switched on while unlocked");
    press('D');
    check(oled_on == 0, "late OLED off after D");

    printf("\n%d/%d checks passed\n", checks - failures, checks);
    return failures ? 1 : 0;
}
