/*
 * keypad.c - 4x4 membrane keypad scanner with debounce and line check.
 *
 * Rows are open-drain outputs (released = high via pull-up, active = low).
 * Columns are inputs with pull-ups. A pressed key connects its row to its
 * column, so the column reads low while that row is driven low.
 * Open-drain rows mean two keys pressed at once can never short a high
 * output to a low one.
 *
 *   Keypad pin  Signal  Nucleo header  STM32 pin
 *   1           R1      D9             PC7
 *   2           R2      D10            PB6
 *   3           R3      D11            PA7
 *   4           R4      D12            PA6
 *   5           C1      A0             PA0
 *   6           C2      A1             PA1
 *   7           C3      A2             PA4
 *   8           C4      A3             PB0
 */
#include "board.h"
#include "gpio.h"

#define DEBOUNCE_MS 25u
#define SCAN_MS     5u

static const pin_t ROWS[4] = { { GPIOC, 7 }, { GPIOB, 6 }, { GPIOA, 7 }, { GPIOA, 6 } };
static const pin_t COLS[4] = { { GPIOA, 0 }, { GPIOA, 1 }, { GPIOA, 4 }, { GPIOB, 0 } };

static const char KEYMAP[4][4] = {
    { '1', '2', '3', 'A' },
    { '4', '5', '6', 'B' },
    { '7', '8', '9', 'C' },
    { '*', '0', '#', 'D' },
};

static char     raw_last;
static char     stable;
static uint32_t raw_since;
static uint32_t last_scan;
static char     pending;
static uint8_t  last_r, last_c, cand_r, cand_c;

void keypad_init(void)
{
    for (int i = 0; i < 4; i++) {
        gpio_mode(&ROWS[i], GPIO_MODE_OUTPUT, GPIO_PULL_UP, 1);
        gpio_write(&ROWS[i], 1);                     /* released */
        gpio_mode(&COLS[i], GPIO_MODE_INPUT, GPIO_PULL_UP, 0);
    }
}

static char scan_raw(void)
{
    char found = 0;
    for (int r = 0; r < 4 && !found; r++) {
        gpio_write(&ROWS[r], 0);
        delay_us(20);                                /* let the line settle */
        for (int c = 0; c < 4; c++) {
            if (!gpio_read(&COLS[c])) {
                found = KEYMAP[r][c];
                cand_r = (uint8_t)(r + 1);
                cand_c = (uint8_t)(c + 1);
                break;
            }
        }
        gpio_write(&ROWS[r], 1);
    }
    delay_us(20);
    return found;
}

void keypad_poll(void)
{
    uint32_t now = millis();
    if ((now - last_scan) < SCAN_MS) return;
    last_scan = now;

    char raw = scan_raw();
    if (raw != raw_last) {
        raw_last  = raw;
        raw_since = now;
        return;
    }
    if (raw != stable && (now - raw_since) >= DEBOUNCE_MS) {
        stable = raw;
        if (stable) {             /* press edge only; releases are ignored */
            pending = stable;
            last_r = cand_r;
            last_c = cand_c;
        }
    }
}

char keypad_get_event(void)
{
    char k = pending;
    pending = 0;
    return k;
}

void keypad_last_pos(uint8_t *row, uint8_t *col)
{
    *row = last_r;
    *col = last_c;
}

int keypad_check_lines(char *msg)
{
    /* With every row released and no key pressed, all 8 lines must read
     * high. A low line means it is shorted to GND (or a key is held). */
    for (int i = 0; i < 4; i++) gpio_write(&ROWS[i], 1);
    delay_us(50);
    for (int i = 0; i < 4; i++) {
        if (!gpio_read(&ROWS[i])) {
            static const char m[] = "Row R? stuck LOW";
            for (int j = 0; j < 17; j++) msg[j] = m[j];
            msg[5] = (char)('1' + i);
            return 1;
        }
        if (!gpio_read(&COLS[i])) {
            static const char m[] = "Col C? stuck LOW";
            for (int j = 0; j < 17; j++) msg[j] = m[j];
            msg[5] = (char)('1' + i);
            return 1;
        }
    }
    msg[0] = 0;
    return 0;
}
