#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>
#include "stm32f401_regs.h"

typedef struct {
    GPIO_TypeDef *port;
    uint8_t       n;
} pin_t;

void gpio_mode(const pin_t *p, uint32_t mode, uint32_t pull, int open_drain);

static inline void gpio_write(const pin_t *p, int high)
{
    p->port->BSRR = high ? (1UL << p->n) : (1UL << (p->n + 16));
}

static inline int gpio_read(const pin_t *p)
{
    return (int)((p->port->IDR >> p->n) & 1UL);
}

void board_init(void);

#endif
