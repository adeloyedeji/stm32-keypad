/*
 * i2c.c - minimal polled I2C controller driver (transmit only), RM0368 §18.
 *
 *   LCD  bus: I2C1  SCL = PB8 (D15, AF4)   SDA = PB9 (D14, AF4)   100 kHz
 *   OLED bus: I2C3  SCL = PA8 (D7,  AF4)   SDA = PB4 (D5,  AF9)   400 kHz
 *
 * All four pins are 5 V tolerant. Internal pull-ups are enabled as well, so
 * an unplugged device is reported as "not found" instead of hanging.
 */
#include "i2c.h"
#include "board.h"
#include "gpio.h"
#include "config.h"
#include "stm32f401_regs.h"

#define I2C_TIMEOUT_US 2000u

/* register offsets (RM0368 §18.6) */
#define R_CR1   0x00u
#define R_CR2   0x04u
#define R_DR    0x10u
#define R_SR1   0x14u
#define R_SR2   0x18u
#define R_CCR   0x1Cu
#define R_TRISE 0x20u
#define REG(b, off) REG32((b)->base + (off))

typedef struct {
    uint32_t base;
    uint32_t rcc_bit;      /* in RCC_APB1ENR */
    pin_t    scl, sda;
    uint8_t  af_scl, af_sda;
    uint32_t hz;
} bus_cfg_t;

static uint32_t bus_hz[2];          /* current clock, 0 = default */

static const bus_cfg_t BUS[2] = {
    [I2C_BUS_LCD]  = { I2C1_BASE, RCC_APB1ENR_I2C1EN, { GPIOB, 8 }, { GPIOB, 9 }, 4, 4, 100000u },
    [I2C_BUS_OLED] = { I2C3_BASE, RCC_APB1ENR_I2C3EN, { GPIOA, 8 }, { GPIOB, 4 }, 4, 9, 400000u },
};

static void set_af(const pin_t *p, uint32_t af)
{
    uint32_t idx = p->n >> 3, sh = (p->n & 7u) * 4u;
    p->port->AFR[idx] = (p->port->AFR[idx] & ~(0xFUL << sh)) | (af << sh);
}

/* Wait until (SR1 & mask) is set. 0 = ok, -1 = NACK, -2 = error/timeout. */
static int wait_sr1(const bus_cfg_t *b, uint32_t mask)
{
    for (uint32_t t = 0; t < I2C_TIMEOUT_US; t++) {
        uint32_t sr1 = REG(b, R_SR1);
        if (sr1 & I2C_SR1_AF) {
            REG(b, R_SR1) = ~I2C_SR1_AF;          /* rc_w0: write 0 to clear */
            return -1;
        }
        if (sr1 & (I2C_SR1_BERR | I2C_SR1_ARLO)) {
            REG(b, R_SR1) = ~(I2C_SR1_BERR | I2C_SR1_ARLO);
            return -2;
        }
        if (sr1 & mask) return 0;
        delay_us(1);
    }
    return -2;
}

/* Free a bus left stuck by a target that was mid-byte when we reset:
 * clock SCL by hand until SDA is released, then send a STOP. */
static void bus_recover(const bus_cfg_t *b)
{
    gpio_mode(&b->scl, GPIO_MODE_OUTPUT, GPIO_PULL_UP, 1);
    gpio_mode(&b->sda, GPIO_MODE_OUTPUT, GPIO_PULL_UP, 1);
    gpio_write(&b->sda, 1);
    for (int i = 0; i < 9 && !gpio_read(&b->sda); i++) {
        gpio_write(&b->scl, 0); delay_us(5);
        gpio_write(&b->scl, 1); delay_us(5);
    }
    gpio_write(&b->sda, 0); delay_us(5);        /* STOP: SDA rises while SCL high */
    gpio_write(&b->scl, 1); delay_us(5);
    gpio_write(&b->sda, 1); delay_us(5);
}

static void periph_setup(const bus_cfg_t *b)
{
    uint32_t mhz = CPU_HZ / 1000000UL;          /* APB1 = 16 MHz */
    uint32_t hz  = bus_hz[b == &BUS[0] ? 0 : 1];
    if (!hz) hz = b->hz;
    REG(b, R_CR1) = I2C_CR1_SWRST;
    REG(b, R_CR1) = 0;
    REG(b, R_CR2) = mhz;
    if (hz > 100000u) {
        /* Fast mode, DUTY=0: period = 3 * CCR * Tpclk -> CCR 14 = 381 kHz */
        uint32_t ccr = (CPU_HZ + 3u * hz - 1u) / (3u * hz);
        REG(b, R_CCR)   = (1UL << 15) | ccr;
        REG(b, R_TRISE) = (mhz * 300u) / 1000u + 1u;   /* 300 ns max rise */
    } else {
        REG(b, R_CCR)   = CPU_HZ / (2u * hz);          /* Sm: 80 */
        REG(b, R_TRISE) = mhz + 1u;                    /* 1000 ns max rise */
    }
    REG(b, R_CR1) = I2C_CR1_PE;
}

void i2c_init(i2c_bus_t bus)
{
    const bus_cfg_t *b = &BUS[bus];
    RCC_APB1ENR |= b->rcc_bit;
    bus_recover(b);
    gpio_mode(&b->scl, GPIO_MODE_AF, GPIO_PULL_UP, 1);
    gpio_mode(&b->sda, GPIO_MODE_AF, GPIO_PULL_UP, 1);
    set_af(&b->scl, b->af_scl);
    set_af(&b->sda, b->af_sda);
    periph_setup(b);
}

int i2c_write(i2c_bus_t bus, uint8_t addr7, const uint8_t *data, uint32_t len)
{
    const bus_cfg_t *b = &BUS[bus];

    uint32_t t = 0;                             /* wait for an idle bus */
    while (REG(b, R_SR2) & I2C_SR2_BUSY) {
        if (++t > I2C_TIMEOUT_US) { i2c_init(bus); return -2; }
        delay_us(1);
    }

    REG(b, R_CR1) |= I2C_CR1_START;
    int rc = wait_sr1(b, I2C_SR1_SB);
    if (rc) goto fail;

    REG(b, R_DR) = (uint32_t)addr7 << 1;        /* write direction */
    rc = wait_sr1(b, I2C_SR1_ADDR);
    if (rc) goto fail;
    (void)REG(b, R_SR1); (void)REG(b, R_SR2);   /* clear ADDR */

    for (uint32_t i = 0; i < len; i++) {
        rc = wait_sr1(b, I2C_SR1_TXE);
        if (rc) goto fail;
        REG(b, R_DR) = data[i];
    }
    if (len) {
        rc = wait_sr1(b, I2C_SR1_BTF);
        if (rc) goto fail;
    }
    REG(b, R_CR1) |= I2C_CR1_STOP;
    return 0;

fail:
    REG(b, R_CR1) |= I2C_CR1_STOP;
    if (rc == -2) periph_setup(b);              /* clear a confused peripheral */
    return rc;
}

void i2c_set_hz(i2c_bus_t bus, uint32_t hz)
{
    bus_hz[bus] = hz;
    periph_setup(&BUS[bus]);
}

uint32_t i2c_get_hz(i2c_bus_t bus)
{
    return bus_hz[bus] ? bus_hz[bus] : BUS[bus].hz;
}

int i2c_lines(i2c_bus_t bus)
{
    const bus_cfg_t *b = &BUS[bus];
    return (gpio_read(&b->scl) ? 1 : 0) | (gpio_read(&b->sda) ? 2 : 0);
}

int i2c_probe(i2c_bus_t bus, uint8_t addr7)
{
    return i2c_write(bus, addr7, 0, 0) == 0;
}
