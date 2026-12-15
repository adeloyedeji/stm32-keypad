#ifndef I2C_H
#define I2C_H

#include <stdint.h>

/* Two independent I2C controller buses:
 *   I2C_BUS_LCD  = I2C1 on PB8 (SCL, D15) / PB9 (SDA, D14), 100 kHz.
 *                  The LCD backpack pulls this bus up to 5 V (pins are FT).
 *   I2C_BUS_OLED = I2C3 on PA8 (SCL, D7)  / PB4 (SDA, D5),  400 kHz.
 *                  The OLED module is powered from 3.3 V.
 * All calls time out instead of hanging. */
typedef enum { I2C_BUS_LCD = 0, I2C_BUS_OLED = 1 } i2c_bus_t;

void i2c_init(i2c_bus_t bus);
/* Returns 0 on success, -1 if the device did not acknowledge, -2 on
 * bus error / timeout. len may be 0 (address-only probe). */
int  i2c_write(i2c_bus_t bus, uint8_t addr7, const uint8_t *data, uint32_t len);
int  i2c_probe(i2c_bus_t bus, uint8_t addr7);
/* Change the bus clock (e.g. drop to 100 kHz for long wires). */
void i2c_set_hz(i2c_bus_t bus, uint32_t hz);
uint32_t i2c_get_hz(i2c_bus_t bus);
/* Idle line levels: bit0 = SCL high, bit1 = SDA high (3 = healthy). */
int  i2c_lines(i2c_bus_t bus);

#endif
