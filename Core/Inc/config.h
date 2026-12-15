/*
 * config.h - user settings. Change the PIN and timings here.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* The 6-character PIN. Allowed characters: 0-9 and A-D.
 * '*' and '#' are reserved as editing keys (backspace / clear). */
#define APP_PIN               "1234AB"
#define APP_PIN_LEN           6

#define APP_MAX_ATTEMPTS      3      /* wrong tries before a restart        */
#define APP_REVEAL_MS         600    /* how long a typed key stays visible  */
#define APP_RESTART_COUNTDOWN 5      /* seconds shown before the reset      */

#define CPU_HZ                16000000UL  /* HSI, the reset-default clock   */
#define UART_BAUD             115200UL    /* ST-LINK virtual COM port       */

/* I2C address of the LCD backpack. 0 = auto-detect (tries 0x27, 0x3F and
 * then the rest of the PCF8574/PCF8574A ranges). PCF8574T boards are
 * usually 0x27, PCF8574AT boards 0x3F. */
#define LCD_I2C_ADDR          0

/* OLED column offset: 0 for SSD1306 modules (the usual 0.96"), 2 for
 * SH1106-based modules (usually 1.3"), whose RAM is 132 columns wide. */
#define OLED_COL_OFFSET       0

#endif /* CONFIG_H */
