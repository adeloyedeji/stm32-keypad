#ifndef OLED_DRIVER_H
#define OLED_DRIVER_H

#include <stdint.h>

/* 0.96" 128x64 monochrome OLED, SSD1306 controller, I2C (I2C_BUS_OLED). */
#define OLED_W     128
#define OLED_H     64
#define OLED_PAGES (OLED_H / 8)

/* Finds the OLED (0x3C or 0x3D), initialises it and leaves the panel OFF.
 * Returns the 7-bit address, or 0 if no OLED answered. */
uint8_t oled_begin(void);
uint8_t oled_address(void);
/* After a failed oled_begin(): writes a one-line diagnosis (line levels,
 * every address answering on both buses) into out. */
void    oled_diagnose(char *out, unsigned size);
void    oled_power(int on);                 /* panel on/off (keeps RAM)  */

/* drawing into the frame buffer; oled_flush() sends changed pages */
void    oled_clear(void);
void    oled_text(int x, int page, const char *s, int scale);   /* 5x7 font */
int     oled_text_width(const char *s, int scale);
void    oled_hline(int x0, int x1, int y);
void    oled_flush(void);

#endif
