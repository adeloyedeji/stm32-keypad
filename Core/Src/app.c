/*
 * app.c - screens and state machine for a 20x4 LCD.
 *
 *  LCD_SEARCH -> SPLASH -> DET_MCU -> DET_LCD -> DET_KPD -> DET_DONE
 *             -> PROMPT <-> VERIFY -> GRANTED -> HOME (D = lock -> PROMPT)
 *                                  -> DENIED  -> PROMPT
 *                                  -> LOCKOUT -> system reset
 *
 * PIN entry: 0-9 / A-D are PIN characters. Each one is shown for
 * APP_REVEAL_MS and then turned into '*'. '*' = delete, '#' = clear.
 * The PIN is checked automatically once 6 characters are entered.
 */
#include <stdint.h>
#include "app.h"
#include "board.h"
#include "config.h"
#include "oled.h"
#include "i2c.h"

typedef enum {
    ST_LCD_SEARCH, ST_SPLASH, ST_DET_MCU, ST_DET_LCD, ST_DET_KPD, ST_DET_DONE,
    ST_PROMPT, ST_VERIFY, ST_GRANTED, ST_DENIED, ST_LOCKOUT, ST_HOME
} state_t;

#define NO_REVEAL 0xFFu

static state_t  st;
static uint32_t t_enter;      /* millis() when the state was entered      */
static uint32_t t_mark;       /* per-state timer for animations / rechecks */
static int      anim;         /* per-state animation step                 */
static int      kpd_fault;
static char     pin[APP_PIN_LEN + 1];
static uint8_t  entered;
static uint8_t  reveal_idx = NO_REVEAL;
static uint32_t reveal_t;
static uint8_t  fails;
static uint8_t  home_page;
static uint32_t unlock_t;
static int      blink_on = -1;
static uint32_t t_note;       /* last "still waiting" log */
static uint16_t lcd_err_seen;
static uint32_t t_oled;       /* last OLED search */
static uint8_t  oled_tries;
static uint32_t t_err;
static char     buf[LCD_COLS + 1];

/* ------------------------------------------------------------------ */
/* tiny string helpers (no printf on the target)                       */
/* ------------------------------------------------------------------ */
static char *put_s(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *put_c(char *d, char c)        { *d++ = c; *d = 0; return d; }
static char *put_u(char *d, uint32_t v, int width)
{
    char tmp[10]; int n = 0;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 10);
    while (n < width) tmp[n++] = '0';
    while (n) *d++ = tmp[--n];
    *d = 0;
    return d;
}
static char *put_hex(char *d, uint32_t v, int digits)
{
    static const char hx[] = "0123456789ABCDEF";
    for (int i = digits - 1; i >= 0; i--) *d++ = hx[(v >> (4 * i)) & 0xF];
    *d = 0;
    return d;
}
static char *put_time(char *d, uint32_t s)
{
    d = put_u(d, s / 3600u, 2); d = put_c(d, ':');
    d = put_u(d, (s / 60u) % 60u, 2); d = put_c(d, ':');
    return put_u(d, s % 60u, 2);
}

/* text on the left, status glyph in the last column */
static void status_line(uint8_t row, const char *text, char glyph)
{
    char line[LCD_COLS + 1];
    int n = 0;
    while (text[n] && n < LCD_COLS - 1) { line[n] = text[n]; n++; }
    while (n < LCD_COLS - 1) line[n++] = ' ';
    line[n++] = glyph ? glyph : ' ';
    line[n] = 0;
    lcd_line(row, line);
}

static void log_key(const char *prefix, char key)
{
    char line[48];
    uint8_t r, c;
    keypad_last_pos(&r, &c);
    char *p = put_s(line, prefix);
    p = put_c(p, key);
    p = put_s(p, " at R");
    p = put_u(p, r, 1);
    p = put_s(p, " C");
    p = put_u(p, c, 1);
    put_c(p, '\n');
    log_str(line);
}

static void show4(const char *l0, const char *l1, const char *l2, const char *l3)
{
    lcd_line(0, l0); lcd_line(1, l1); lcd_line(2, l2); lcd_line(3, l3);
}

static int is_pin_char(char k)
{
    return (k >= '0' && k <= '9') || (k >= 'A' && k <= 'D');
}

/* Compare without an early exit, so timing does not leak the position of
 * the first wrong character. */
static int pin_matches(void)
{
    static const char expected[] = APP_PIN;
    uint8_t diff = 0;
    for (int i = 0; i < APP_PIN_LEN; i++) diff |= (uint8_t)(pin[i] ^ expected[i]);
    return diff == 0;
}

static void wipe_pin(void)
{
    for (int i = 0; i <= APP_PIN_LEN; i++) ((volatile char *)pin)[i] = 0;
    entered = 0;
    reveal_idx = NO_REVEAL;
}

/* ------------------------------------------------------------------ */
/* screens                                                             */
/* ------------------------------------------------------------------ */
static void draw_pin_line(void)
{
    char *p = put_s(buf, "    ");                     /* centre 11 chars */
    for (uint8_t i = 0; i < APP_PIN_LEN; i++) {
        char c = '_';
        if (i < entered) c = (i == reveal_idx) ? pin[i] : '*';
        p = put_c(p, c);
        if (i + 1 < APP_PIN_LEN) p = put_c(p, ' ');
    }
    lcd_line(2, buf);
}

static void draw_prompt(void)
{
    char *p = put_c(buf, GLYPH_LOCK);
    p = put_s(p, " SECURE ACCESS  ");
    p = put_u(p, (uint32_t)fails + 1, 1);
    p = put_c(p, '/');
    put_u(p, APP_MAX_ATTEMPTS, 1);
    lcd_line(0, buf);
    lcd_line(1, "Enter 6-digit PIN:");
    draw_pin_line();
    lcd_line(3, "*=Delete   #=Clear");
}

static void draw_uptime(void)
{
    char *p = put_s(buf, "Uptime    ");
    put_time(p, (millis() - unlock_t) / 1000u);
    lcd_line(1, buf);
}

/* OLED: big system uptime (since power-up / reset), plus how long it has
 * been unlocked. Only ever drawn while unlocked. */
static void draw_oled(void)
{
    char t[24], *p;
    uint32_t now  = millis();
    uint32_t up   = now / 1000u;
    uint32_t days = up / 86400u;
    uint32_t hh = (up / 3600u) % 24u, mm = (up / 60u) % 60u, ss = up % 60u;

    oled_clear();
    oled_text((OLED_W - oled_text_width("SYSTEM UPTIME", 1)) / 2, 0, "SYSTEM UPTIME", 1);
    oled_hline(0, OLED_W - 1, 11);

    /* "HH:MM" at 3x (15x21 px) and ":SS" at 2x next to it: 124 px wide */
    p = put_u(t, hh, 2); p = put_c(p, ':'); put_u(p, mm, 2);
    oled_text(2, 2, t, 3);
    p = put_c(t, ':'); put_u(p, ss, 2);
    oled_text(2 + oled_text_width("00:00", 3) + 3, 3, t, 2);

    if (days) {
        p = put_c(t, '+'); p = put_u(p, days, 1);
        put_s(p, days == 1 ? " DAY" : " DAYS");
        oled_text((OLED_W - oled_text_width(t, 1)) / 2, 5, t, 1);
    }
    p = put_s(t, "OPEN FOR ");
    put_time(p, (now - unlock_t) / 1000u);
    oled_text((OLED_W - oled_text_width(t, 1)) / 2, 6, t, 1);
    oled_text((OLED_W - oled_text_width("PRESS D TO LOCK", 1)) / 2, 7, "PRESS D TO LOCK", 1);
    oled_flush();
}

/* Look for the OLED; log the result. On failure, log a diagnosis on the
 * first try and every ~30 s after that (it is retried every 2 s). */
static void oled_search(int first)
{
    char line[200];
    uint8_t o = oled_begin();
    if (o) {
        char *p = put_s(line, "[hw] OLED found at I2C 0x");
        p = put_hex(p, o, 2);
        p = put_s(p, i2c_get_hz(I2C_BUS_OLED) > 100000u ? " (400 kHz" : " (100 kHz");
        put_s(p, st == ST_HOME || st == ST_GRANTED ? ", unlocked: on)\n" : ", off until unlock)\n");
        log_str(line);
        if (st == ST_HOME || st == ST_GRANTED) { draw_oled(); oled_power(1); }
        return;
    }
    if (first) log_str("[hw] no OLED at 0x3C/0x3D on D7/D5 - retrying every 2 s\n");
    if (first || (++oled_tries % 15u) == 0) {
        oled_diagnose(line, sizeof line);
        log_str(line);
    }
}

static void oled_off(void)
{
    oled_power(0);
    oled_clear();          /* wipe the panel RAM so nothing old reappears */
    oled_flush();
}

static void draw_home(void)
{
    char *p = put_c(buf, GLYPH_UNLOCK);
    put_s(p, " HOME      UNLOCKED");
    lcd_line(0, buf);
    switch (home_page) {
    case 0:                                    /* A: status */
        draw_uptime();
        p = put_s(buf, "LCD 0x");
        p = put_hex(p, lcd_address(), 2);
        put_s(p, "    KPD 4x4");
        lcd_line(2, buf);
        break;
    case 1:                                    /* B: system */
        p = put_s(buf, "MCU STM32F401 ID");
        put_hex(p, mcu_dev_id(), 3);
        lcd_line(1, buf);
        p = put_s(buf, "Flash ");
        p = put_u(p, mcu_flash_kb(), 1);
        put_s(p, "K  16MHz");
        lcd_line(2, buf);
        break;
    default:                                   /* C: help */
        lcd_line(1, "D locks the door");
        lcd_line(2, "PIN is in config.h");
        break;
    }
    lcd_line(3, "A/B/C=page  D=lock");
}

/* ------------------------------------------------------------------ */
/* state machine                                                       */
/* ------------------------------------------------------------------ */
static void enter(state_t s)
{
    st = s;
    t_enter = t_mark = millis();
    anim = -1;
    char *p;

    switch (s) {
    case ST_LCD_SEARCH:
        log_str("[hw] searching for the I2C LCD on PB8/PB9 ...\n");
        break;

    case ST_SPLASH:
        show4("  HARDWARE  DETECT", "   NUCLEO-F401RE", "", "   starting up...");
        break;

    case ST_DET_MCU: {
        uint16_t id = mcu_dev_id();
        lcd_line(0, "=== HW DETECTION ===");
        if (id == 0x433) {
            p = put_s(buf, "MCU  F401RE ");
        } else {
            p = put_s(buf, "MCU  ID 0x");
            p = put_hex(p, id, 3);
            p = put_c(p, ' ');
        }
        p = put_u(p, mcu_flash_kb(), 1);
        put_s(p, "KB");
        status_line(1, buf, id == 0x433 ? GLYPH_CHECK : GLYPH_CROSS);
        lcd_line(2, "LCD  ...");
        lcd_line(3, "KPD  ...");
        log_str("[hw] MCU detected\n");
        break;
    }

    case ST_DET_LCD:
        log_str("[hw] LCD 20x4 ready, detection screen shown\n");
        p = put_s(buf, "LCD 0x");
        p = put_hex(p, lcd_address(), 2);
        if (oled_address()) {
            p = put_s(p, "  OLED 0x");
            put_hex(p, oled_address(), 2);
            status_line(2, buf, GLYPH_CHECK);
        } else {
            put_s(p, "  OLED --");
            status_line(2, buf, GLYPH_CROSS);
        }
        break;

    case ST_DET_KPD:
        log_str("[hw] checking keypad lines (rows D9-D12, cols A0-A3)\n");
        kpd_fault = -1;
        lcd_line(3, "KPD  checking...");
        break;

    case ST_DET_DONE:
        lcd_line(0, "=== HW CHECK: OK ===");
        log_str("[hw] all hardware detected\n");
        break;

    case ST_PROMPT:
        {
            char line[32];
            char *q = put_s(line, "[auth] PIN prompt, try ");
            q = put_u(q, (uint32_t)fails + 1, 1);
            q = put_c(q, '/');
            q = put_u(q, APP_MAX_ATTEMPTS, 1);
            put_c(q, '\n');
            log_str(line);
        }
        wipe_pin();
        led_set(0);
        lcd_backlight(1);
        oled_off();
        draw_prompt();
        break;

    case ST_VERIFY:
        lcd_line(1, "");
        lcd_line(2, "    Verifying...");
        lcd_line(3, "");
        break;

    case ST_GRANTED:
        p = put_c(buf, GLYPH_CHECK);
        put_s(p, " ACCESS GRANTED");
        show4(buf, "", "      Welcome!", "");
        led_set(1);
        unlock_t = millis();
        draw_oled();
        oled_power(1);
        log_str("[auth] PIN accepted\n");
        break;

    case ST_DENIED: {
        uint32_t left = APP_MAX_ATTEMPTS - fails;
        p = put_c(buf, GLYPH_CROSS);
        put_s(p, " WRONG PIN");
        char l2[LCD_COLS + 1];
        p = put_u(put_s(l2, "   "), left, 1);
        put_s(p, left == 1 ? " try left" : " tries left");
        show4(buf, "", l2, "");
        log_str("[auth] wrong PIN\n");
        break;
    }

    case ST_LOCKOUT:
        log_str("[auth] too many wrong PINs, restarting\n");
        show4("!! TOO MANY TRIES !!", "", "", "   3 wrong PINs");
        break;

    case ST_HOME:
        log_str("[app] home page\n");
        home_page = 0;
        draw_home();
        break;
    }
}

void app_init(void)
{
    fails = 0;
    enter(ST_LCD_SEARCH);
}

void app_tick(void)
{
    uint32_t now = millis();
    uint32_t el  = now - t_enter;
    char     key = keypad_get_event();
    char     msg[17];

    if (st != ST_LCD_SEARCH && (now - t_err) >= 1000u && lcd_errors() != lcd_err_seen) {
        t_err = now;
        lcd_err_seen = lcd_errors();
        char line[48];
        char *p = put_s(line, "[lcd] I2C transfer errors so far: ");
        p = put_u(p, lcd_err_seen, 1);
        put_s(p, "\n");
        log_str(line);
    }

    if (st != ST_LCD_SEARCH && !oled_address() && (now - t_oled) >= 2000u) {
        t_oled = now;
        oled_search(0);
    }

    switch (st) {
    case ST_LCD_SEARCH:
        /* Nothing can be shown yet: fast-blink LD2 and retry every second. */
        led_set(((now / 100u) & 1u) != 0);
        if (anim < 0 || (now - t_mark) >= 1000u) {
            t_mark = now;
            uint8_t a = lcd_begin();
            if (a) {
                char logline[64];   /* NOT buf: log lines are longer than a row */
                char *p = put_s(logline, "[hw] LCD found at I2C 0x");
                p = put_hex(p, a, 2);
                put_c(p, '\n');
                log_str(logline);
                oled_search(1);
                enter(ST_SPLASH);
            } else {
                if (anim < 0) log_str("[hw] no LCD on I2C yet, check SDA/SCL/VCC/GND\n");
                anim = 0;
            }
        }
        break;

    case ST_SPLASH: {               /* progress bar on row 3, 1.6 s */
        int blocks = (int)(el * LCD_COLS / 1600u);
        if (blocks > LCD_COLS) blocks = LCD_COLS;
        if (blocks != anim) {
            for (int i = 0; i < LCD_COLS; i++) buf[i] = (i < blocks) ? GLYPH_BLOCK : ' ';
            buf[LCD_COLS] = 0;
            lcd_line(2, buf);
            led_set(blocks & 1);
            anim = blocks;
        }
        if (el >= 1800u) enter(ST_DET_MCU);
        break;
    }

    case ST_DET_MCU:
        if (el >= 700u) enter(ST_DET_LCD);
        break;

    case ST_DET_LCD:
        if (el >= 700u) enter(ST_DET_KPD);
        break;

    case ST_DET_KPD:
        if (kpd_fault != 1 && key && el >= 500u) {
            uint8_t r, c;
            keypad_last_pos(&r, &c);
            char *p = put_s(buf, "KPD  4x4 key");
            p = put_c(p, key);
            p = put_s(p, " R");
            p = put_u(p, r, 1);
            p = put_c(p, 'C');
            put_u(p, c, 1);
            status_line(3, buf, GLYPH_CHECK);
            log_key("[hw] keypad 4x4 detected, key ", key);
            enter(ST_DET_DONE);
            break;
        }
        if ((now - t_mark) >= 400u) {     /* re-check lines + animate */
            t_mark = now;
            int fault = keypad_check_lines(msg);
            if (fault) {
                if (kpd_fault != 1) {
                    char *p = put_s(buf, "KPD ");
                    put_s(p, msg);
                    lcd_line(3, buf);
                    lcd_line(0, "!! KEYPAD  FAULT !!");
                    log_str("[hw] keypad fault: "); log_str(msg); log_str("\n");
                }
                kpd_fault = 1;
                led_set(((now / 400u) & 1u) != 0);
            } else {
                if (kpd_fault != 0) {
                    lcd_line(0, "=== HW DETECTION ===");
                    log_str("[hw] keypad lines OK -> press any key to confirm\n");
                    t_note = now;
                }
                if ((now - t_note) >= 5000u) {
                    t_note = now;
                    log_str("[hw] still waiting for a key press\n");
                }
                kpd_fault = 0;
                anim = (anim + 1) % 4;
                char *p = put_s(buf, "KPD  press a key");
                for (int i = 0; i < anim; i++) p = put_c(p, '.');
                lcd_line(3, buf);
                led_set(anim & 1);
            }
        }
        break;

    case ST_DET_DONE:
        if (el >= 2000u) enter(ST_PROMPT);
        break;

    case ST_PROMPT:
        if (key && entered < APP_PIN_LEN) {
            if (is_pin_char(key)) {
                char line[24];
                char *q = put_s(line, "[kpd] PIN char ");
                q = put_u(q, (uint32_t)entered + 1, 1);
                put_s(q, "/6\n");
                log_str(line);
                pin[entered] = key;
                reveal_idx = entered;       /* earlier reveal is masked now */
                reveal_t = now;
                entered++;
                draw_pin_line();
            } else if (key == '*' && entered > 0) {   /* delete */
                entered--;
                pin[entered] = 0;
                reveal_idx = NO_REVEAL;
                draw_pin_line();
            } else if (key == '#') {                  /* clear */
                wipe_pin();
                draw_pin_line();
            }
        }
        if (reveal_idx != NO_REVEAL && (now - reveal_t) >= APP_REVEAL_MS) {
            reveal_idx = NO_REVEAL;
            draw_pin_line();
            if (entered == APP_PIN_LEN) enter(ST_VERIFY);
        }
        break;

    case ST_VERIFY:
        if (el >= 600u) {
            int ok = pin_matches();
            wipe_pin();
            if (ok) {
                fails = 0;
                enter(ST_GRANTED);
            } else {
                fails++;
                enter(fails >= APP_MAX_ATTEMPTS ? ST_LOCKOUT : ST_DENIED);
            }
        }
        break;

    case ST_GRANTED:
        if (el >= 1500u) enter(ST_HOME);
        break;

    case ST_DENIED:
        if (el >= 1800u) enter(ST_PROMPT);
        break;

    case ST_LOCKOUT: {
        int left = APP_RESTART_COUNTDOWN - (int)(el / 1000u);
        if (left != anim) {
            anim = left;
            char *p = put_s(buf, "  Restarting in ");
            put_u(p, (uint32_t)(left < 0 ? 0 : left), 1);
            lcd_line(2, buf);
        }
        int on = ((now / 250u) & 1u) != 0;          /* flash LED + backlight */
        if (on != blink_on) { blink_on = on; led_set(on); lcd_backlight(on); }
        if (left <= 0) {
            lcd_backlight(1);
            show4("", "   Restarting...", "", "");
            delay_ms(300);
            system_reset();                          /* back to detection */
        }
        break;
    }

    case ST_HOME:
        if (key) log_key("[kpd] home key ", key);
        if (key == 'A' || key == 'B' || key == 'C') {
            home_page = (uint8_t)(key - 'A');
            draw_home();
        } else if (key == 'D') {
            log_str("[auth] locked by user\n");
            fails = 0;
            enter(ST_PROMPT);
        } else if ((now - t_mark) >= 1000u) {
            t_mark = now;
            if (home_page == 0) draw_uptime();       /* only the clock line */
            draw_oled();                             /* changed pages only  */
        }
        break;
    }
}
