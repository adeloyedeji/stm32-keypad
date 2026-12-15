# Known issues

Found by static review of the firmware. Not yet reproduced on hardware or fixed.

## 1. The 3-try limit does not survive a reset (high)

**Where:** `Core/Src/app.c` (`fails`, `app_init()`, `ST_LOCKOUT`)

`fails` is a RAM variable that `app_init()` sets to 0 on every boot. The lockout path calls `system_reset()`, so every 3 wrong PINs are followed by a reboot that restores the full allowance. Only the 5 s countdown slows a guesser down. The keyspace is 14^6, about 7.5 million PINs.

**Fix idea:** keep the failure count in something that survives reset, such as an RTC backup register (`RTC_BKPxR`) or a flash word. Consider a growing lockout delay.

## 2. The PIN is stored in plain text and readable from the board (high for real use)

**Where:** `Core/Inc/config.h` (`APP_PIN`), `prebuilt/keypad_lock.bin`, `prebuilt/keypad_lock.elf`

The default PIN `1234AB` is in the repo, and the string appears in plain text in `prebuilt/keypad_lock.bin`. Anyone with an ST-LINK can read flash. The README already says this is a demo.

**Fix idea:** enable RDP read-out protection in the option bytes, and do not ship prebuilt images with the default PIN.

## 3. Rolling over keys can produce a phantom digit (medium)

**Where:** `Core/Src/keypad.c` (`scan_raw()`, `keypad_poll()`)

`scan_raw()` returns only the first pressed key it finds. If `1` and `5` are held and `1` is released first, `5` becomes a new stable press and is queued as an event. During PIN entry this can add an extra digit.

**Fix idea:** track the full set of pressed keys and emit a press only for a key that was not already in the previous set.

## 4. The keypad line check misses most faults (medium)

**Where:** `Core/Src/keypad.c` (`keypad_check_lines()`)

The check only detects lines shorted to GND. It does not detect open wires, lines shorted to VCC, or a dead key. The first key press confirms the keypad, so one dead key can pass detection and only show up when that digit is typed.

**Fix idea:** add a per-key test during detection, for example asking the user to press every key once.

## 5. The OLED can show the last screen after a reset (low)

**Where:** `Core/Src/app.c` (`oled_search()`, `oled_off()`), `Core/Src/oled.c` (`oled_begin()`)

The SSD1306 keeps its display state across an MCU reset. The panel is blanked only in `oled_begin()`, which runs after the LCD is found. If the LCD is missing, a stale "OPEN FOR" screen can stay lit. This contradicts the README's "wiped on restart".

**Fix idea:** send display-off and clear the RAM as the first step in `main()`, before the LCD search.

## 6. The uptime label is inconsistent with the README (low)

**Where:** `Core/Src/app.c` (`draw_uptime()`, `draw_oled()`), `README.md`

The README says page `A` shows "status + uptime". The LCD "Uptime" line is the time since unlock (it uses `unlock_t`). The OLED shows system uptime and "OPEN FOR" separately.

**Fix idea:** rename the LCD line, or change it to show system uptime, and update the README to match.

## 7. The I2C bus is reset every 2 s while the OLED is absent (low)

**Where:** `Core/Src/app.c` (`app_tick()` → `oled_search()`), `Core/Src/oled.c` (`oled_begin()`), `Core/Src/i2c.c` (`i2c_init()`)

When no OLED is found, `app_tick()` calls `oled_search()` every 2 s. That calls `i2c_init()`, which toggles SCL and SDA each time. It is harmless but noisy, and it adds delay if the OLED is plugged in later.

**Fix idea:** back off the retry interval after repeated failures.

## 8. Minor code cleanup

- `board_init()` is declared in both `Core/Inc/gpio.h` and `Core/Inc/board.h`.
- `GLYPH_KEY`, `lcd_clear()`, `lcd_set_cursor()` and `LCD_ROWS` appear unused by the firmware.
- `reveal_t` is only used for the masking timer and could be simpler.
- A held key during keypad check is reported as "stuck LOW". This is documented but may confuse users.
