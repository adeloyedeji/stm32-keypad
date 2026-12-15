/*
 * Host test of oled.c + font5x7.c: the I2C bytes are decoded by a simulated
 * SSD1306 (control byte, page addressing, display on/off), the panel RAM is
 * printed as ASCII art and checked.
 */
#include <stdio.h>
#include <string.h>
#include "oled.h"
#include "i2c.h"
#include "board.h"

static uint8_t gram[8][132];
static int page, col, panel_on, data_bytes, inited;

void i2c_init(i2c_bus_t b) { (void)b; }
int  i2c_probe(i2c_bus_t b, uint8_t a) { return b == I2C_BUS_OLED && a == 0x3C; }
int  i2c_write(i2c_bus_t b, uint8_t a, const uint8_t *d, uint32_t n)
{
    if (b != I2C_BUS_OLED || a != 0x3C) return -1;
    if (n == 0) return 0;
    if (d[0] == 0x40) {                              /* data stream */
        for (uint32_t i = 1; i < n; i++) { if (col < 132) gram[page][col++] = d[i]; data_bytes++; }
        return 0;
    }
    if (d[0] != 0x00) return -1;                     /* command stream */
    for (uint32_t i = 1; i < n; i++) {
        uint8_t c = d[i];
        if (c == 0xAE) panel_on = 0;
        else if (c == 0xAF) panel_on = 1;
        else if (c >= 0xB0 && c <= 0xB7) page = c & 7;
        else if (c <= 0x0F) col = (col & 0xF0) | c;
        else if (c >= 0x10 && c <= 0x1F) col = (col & 0x0F) | ((c & 0x0F) << 4);
        else if (c == 0x8D || c == 0xD5 || c == 0xA8 || c == 0xD3 || c == 0x20 ||
                 c == 0xDA || c == 0x81 || c == 0xD9 || c == 0xDB) { i++; inited++; }
    }
    return 0;
}
void i2c_set_hz(i2c_bus_t b, uint32_t hz) { (void)b; (void)hz; }
uint32_t i2c_get_hz(i2c_bus_t b) { (void)b; return 400000u; }
int  i2c_lines(i2c_bus_t b) { (void)b; return 3; }
void delay_ms(uint32_t ms) { (void)ms; }
void delay_us(uint32_t us) { (void)us; }

static int px(int x, int y) { return (gram[y >> 3][x] >> (y & 7)) & 1; }

static void show(int y0, int y1)
{
    for (int y = y0; y <= y1; y++) {
        printf("  |");
        for (int x = 0; x < 128; x++) putchar(px(x, y) ? '#' : ' ');
        printf("|\n");
    }
}

static int checks, failures;
static void check(int c, const char *w) { checks++; if (!c) { failures++; printf("FAIL %s\n", w); } }

int main(void)
{
    check(oled_begin() == 0x3C, "found at 0x3C");
    check(inited >= 8, "init sequence sent");
    check(panel_on == 0, "panel stays off after begin");
    int lit = 0;
    for (int p = 0; p < 8; p++) for (int x = 0; x < 128; x++) lit |= gram[p][x];
    check(!lit, "RAM cleared at begin");

    /* draw what app.c draws */
    oled_clear();
    oled_text((128 - oled_text_width("SYSTEM UPTIME", 1)) / 2, 0, "SYSTEM UPTIME", 1);
    oled_hline(0, 127, 11);
    oled_text(2, 2, "01:23", 3);
    oled_text(2 + oled_text_width("00:00", 3) + 3, 3, ":45", 2);
    oled_text((128 - oled_text_width("OPEN FOR 00:00:07", 1)) / 2, 6, "OPEN FOR 00:00:07", 1);
    oled_text((128 - oled_text_width("PRESS D TO LOCK", 1)) / 2, 7, "PRESS D TO LOCK", 1);
    data_bytes = 0;
    oled_flush();
    oled_power(1);
    check(panel_on == 1, "panel on");
    printf("first frame: %d data bytes\n", data_bytes);
    show(0, 63);

    /* '1' at 3x: column 1 of the glyph is 0x42 -> rows 1 and 6 lit */
    check(px(2 + 6 * 3 + 3, 16 + 3) && px(2 + 6 * 3 + 3, 16 + 18), "big '1' drawn where expected");
    check(px(0, 11) && px(127, 11), "separator line");
    check(oled_text_width("00:00", 3) + 3 + oled_text_width(":45", 2) + 2 <= 128, "clock fits in 128 px");

    /* one second later: only the seconds and the open-for line change */
    oled_clear();
    oled_text((128 - oled_text_width("SYSTEM UPTIME", 1)) / 2, 0, "SYSTEM UPTIME", 1);
    oled_hline(0, 127, 11);
    oled_text(2, 2, "01:23", 3);
    oled_text(2 + oled_text_width("00:00", 3) + 3, 3, ":46", 2);
    oled_text((128 - oled_text_width("OPEN FOR 00:00:08", 1)) / 2, 6, "OPEN FOR 00:00:08", 1);
    oled_text((128 - oled_text_width("PRESS D TO LOCK", 1)) / 2, 7, "PRESS D TO LOCK", 1);
    data_bytes = 0;
    oled_flush();
    printf("next second: %d data bytes (%d pages)\n", data_bytes, data_bytes / 128);
    check(data_bytes <= 3 * 128, "only changed pages re-sent");

    oled_power(0);
    check(panel_on == 0, "panel off");

    char diag[200];
    oled_diagnose(diag, sizeof diag);
    printf("%s", diag);
    check(strstr(diag, "SCL high, SDA high") && strstr(diag, "D7/D5: 0x3C"), "diagnosis text");
    oled_diagnose(diag, 20);
    check(strlen(diag) < 20, "diagnosis respects buffer size");

    printf("\n%d/%d checks passed\n", checks - failures, checks);
    return failures ? 1 : 0;
}
