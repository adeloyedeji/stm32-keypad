/*
 * main.c - NUCLEO-F401RE keypad lock
 *
 * Find the I2C LCD -> hardware detection view -> 6-character PIN prompt -> home page.
 * Three wrong PINs restart the board. See README.md for wiring.
 */
#include "board.h"
#include "gpio.h"
#include "app.h"

int main(void)
{
    board_init();
    log_str("\n[sys] NUCLEO-F401RE keypad lock booting\n");
    keypad_init();
    app_init();

    for (;;) {
        keypad_poll();
        app_tick();
    }
}
