/*
 * board.h - hardware interface used by the application.
 *
 * app.c only talks to the hardware through these functions, so the same
 * application logic also runs in the host-side test (tests/test_app.c).
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* ---- time ---- */
uint32_t millis(void);
void     delay_ms(uint32_t ms);
void     delay_us(uint32_t us);

/* ---- 20x4 character LCD (HD44780) behind a PCF8574 I2C backpack ---- */
#define LCD_COLS 20
#define LCD_ROWS 4
/* custom glyphs stored in CGRAM (slot 0 is avoided: it is the C string end) */
#define GLYPH_LOCK    '\x01'
#define GLYPH_UNLOCK  '\x02'
#define GLYPH_CHECK   '\x03'
#define GLYPH_CROSS   '\x04'
#define GLYPH_KEY     '\x05'
#define GLYPH_BLOCK   '\xFF'   /* full block, present in the HD44780 ROM */

/* Finds the backpack on the I2C bus and initialises the LCD.
 * Returns the 7-bit address that answered, or 0 if none did. */
uint8_t lcd_begin(void);
uint8_t lcd_address(void);
uint16_t lcd_errors(void);       /* failed I2C transfers to the LCD since boot */
void lcd_backlight(int on);
void lcd_clear(void);
void lcd_set_cursor(uint8_t col, uint8_t row);
void lcd_putc(char c);
void lcd_print(const char *s);
void lcd_line(uint8_t row, const char *s);   /* prints and pads to 20 chars */

/* ---- 4x4 matrix keypad ---- */
void keypad_init(void);
void keypad_poll(void);              /* call often; scans + debounces       */
char keypad_get_event(void);         /* returns newly pressed key or 0      */
/* Checks idle line levels. Returns 0 when OK, otherwise writes a short
 * (<=16 char) fault description into msg and returns non-zero. */
int  keypad_check_lines(char *msg);
void keypad_last_pos(uint8_t *row, uint8_t *col);   /* 1-based */

/* ---- misc ---- */
void     board_init(void);           /* clocks, SysTick, LED, UART; call first */
uint16_t mcu_dev_id(void);
uint16_t mcu_flash_kb(void);
void     led_set(int on);
void     system_reset(void);
void     log_str(const char *s);     /* serial log, 115200 8N1 on ST-LINK VCP */

#endif /* BOARD_H */
