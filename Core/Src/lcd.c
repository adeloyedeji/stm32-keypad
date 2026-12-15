/*
 * lcd.c - 20x4 HD44780 LCD driven through a PCF8574 I2C backpack.
 *
 * The backpack ("MH" / FC-113 style) wires the PCF8574 outputs as:
 *   P0 = RS   P1 = RW   P2 = E   P3 = backlight   P4..P7 = DB4..DB7
 * so every LCD nibble is one PCF8574 byte. Each nibble is strobed with
 * THREE expander writes:  data (E=0) -> data|E -> data (E=0).
 * The first write lets RS and DB4..7 settle before E rises (HD44780 tAS);
 * setting them in the same write as E=1 makes the LCD sometimes latch
 * the wrong RS, read text as a "function set" command and fall out of
 * 4-bit nibble sync (garbled screen). At 100 kHz each expander byte takes
 * ~90 us, longer than every HD44780 pulse/setup time and the 37 us
 * instruction time. RW is always 0 (write only).
 */
#include "board.h"
#include "i2c.h"
#include "config.h"

#define PCF_RS  0x01u
#define PCF_E   0x04u
#define PCF_BL  0x08u

static uint8_t addr;           /* 7-bit I2C address, 0 = not found */
static uint16_t errors;        /* failed I2C transfers since boot     */
static uint8_t bl = PCF_BL;

/* 5x8 custom glyphs, loaded into CGRAM slots 1..5 */
static const uint8_t GLYPHS[5][8] = {
    { 0x0E, 0x11, 0x11, 0x1F, 0x1B, 0x1B, 0x1F, 0x00 },  /* 1: lock closed */
    { 0x0E, 0x10, 0x10, 0x1F, 0x1B, 0x1B, 0x1F, 0x00 },  /* 2: lock open   */
    { 0x00, 0x01, 0x03, 0x16, 0x1C, 0x08, 0x00, 0x00 },  /* 3: check mark  */
    { 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x00, 0x00 },  /* 4: cross       */
    { 0x0E, 0x11, 0x0E, 0x04, 0x04, 0x06, 0x04, 0x06 },  /* 5: key         */
};

static void send(const uint8_t *seq, uint32_t n)
{
    if (i2c_write(I2C_BUS_LCD, addr, seq, n) != 0) errors++;
}

static void write_nibble_raw(uint8_t nib, uint8_t rs)
{
    uint8_t d = (uint8_t)((nib << 4) | rs | bl);
    uint8_t seq[3] = { d, (uint8_t)(d | PCF_E), d };
    send(seq, 3);
}

static void write_byte(uint8_t b, uint8_t rs)
{
    uint8_t hi = (uint8_t)((b & 0xF0u) | rs | bl);
    uint8_t lo = (uint8_t)(((b << 4) & 0xF0u) | rs | bl);
    uint8_t seq[6] = { hi, (uint8_t)(hi | PCF_E), hi,
                       lo, (uint8_t)(lo | PCF_E), lo };
    send(seq, 6);
}

static void cmd(uint8_t c)
{
    write_byte(c, 0);
    if (c == 0x01 || c == 0x02) delay_ms(2);   /* clear / home: 1.52 ms */
}

static uint8_t find_backpack(void)
{
    if (LCD_I2C_ADDR) return i2c_probe(I2C_BUS_LCD, LCD_I2C_ADDR) ? LCD_I2C_ADDR : 0;

    static const uint8_t common[] = { 0x27, 0x3F };
    for (unsigned i = 0; i < sizeof common; i++)
        if (i2c_probe(I2C_BUS_LCD, common[i])) return common[i];
    for (uint8_t a = 0x20; a <= 0x27; a++) if (i2c_probe(I2C_BUS_LCD, a)) return a;  /* PCF8574  */
    for (uint8_t a = 0x38; a <= 0x3F; a++) if (i2c_probe(I2C_BUS_LCD, a)) return a;  /* PCF8574A */
    return 0;
}

uint8_t  lcd_address(void) { return addr; }
uint16_t lcd_errors(void)  { return errors; }

uint8_t lcd_begin(void)
{
    i2c_init(I2C_BUS_LCD);
    addr = find_backpack();
    if (!addr) return 0;

    errors = 0;
    uint8_t off = 0;                 /* all outputs low, E low */
    send(&off, 1);
    delay_ms(50);                    /* > 40 ms after power-on */

    /* reset by instruction (HD44780U datasheet, Figure 24) */
    write_nibble_raw(0x3, 0); delay_ms(5);
    write_nibble_raw(0x3, 0); delay_us(150);
    write_nibble_raw(0x3, 0); delay_us(150);
    write_nibble_raw(0x2, 0); delay_us(150);

    cmd(0x28);   /* 4-bit, 2 "lines" (= 4 rows on a 20x4), 5x8 font */
    cmd(0x08);   /* display off */
    cmd(0x01);   /* clear */
    cmd(0x06);   /* entry mode: increment */

    cmd(0x40 | (1 << 3));            /* CGRAM slot 1 */
    for (int g = 0; g < 5; g++)
        for (int r = 0; r < 8; r++)
            write_byte(GLYPHS[g][r], PCF_RS);

    cmd(0x0C);   /* display on, no cursor */
    cmd(0x80);
    return addr;
}

void lcd_backlight(int on)
{
    bl = on ? PCF_BL : 0;
    if (addr) send(&bl, 1);
}

void lcd_clear(void) { cmd(0x01); }

void lcd_set_cursor(uint8_t col, uint8_t row)
{
    static const uint8_t row_addr[LCD_ROWS] = { 0x00, 0x40, 0x14, 0x54 };
    if (row >= LCD_ROWS) row = LCD_ROWS - 1;
    if (col >= LCD_COLS) col = LCD_COLS - 1;
    cmd((uint8_t)(0x80 | (row_addr[row] + col)));
}

void lcd_putc(char c) { write_byte((uint8_t)c, PCF_RS); }

void lcd_print(const char *s)
{
    while (*s) lcd_putc(*s++);
}

void lcd_line(uint8_t row, const char *s)
{
    lcd_set_cursor(0, row);
    uint8_t n = 0;
    while (*s && n < LCD_COLS) { lcd_putc(*s++); n++; }
    while (n++ < LCD_COLS) lcd_putc(' ');
}
