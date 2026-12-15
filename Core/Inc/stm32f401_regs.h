/*
 * stm32f401_regs.h - minimal register map for the STM32F401RE.
 *
 * Only the peripherals this project uses. Addresses and bit positions are
 * taken from RM0368 (STM32F401xB/C/D/E reference manual). Keeping this
 * self-contained means the project builds without CubeMX/HAL/CMSIS packs.
 */
#ifndef STM32F401_REGS_H
#define STM32F401_REGS_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))
#define REG16(addr) (*(volatile uint16_t *)(addr))

/* ---------------- RCC (RM0368 §6.3) ---------------- */
#define RCC_BASE        0x40023800UL
#define RCC_AHB1ENR     REG32(RCC_BASE + 0x30)
#define RCC_APB1ENR     REG32(RCC_BASE + 0x40)
#define RCC_AHB1ENR_GPIOAEN (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN (1UL << 1)
#define RCC_AHB1ENR_GPIOCEN (1UL << 2)
#define RCC_APB1ENR_USART2EN (1UL << 17)
#define RCC_APB1ENR_I2C1EN   (1UL << 21)
#define RCC_APB1ENR_I2C3EN   (1UL << 23)

/* ---------------- I2C1 (RM0368 §18.6) ---------------- */
#define I2C1_BASE   0x40005400UL
#define I2C3_BASE   0x40005C00UL
#define I2C1_CR1    REG32(I2C1_BASE + 0x00)
#define I2C1_CR2    REG32(I2C1_BASE + 0x04)
#define I2C1_DR     REG32(I2C1_BASE + 0x10)
#define I2C1_SR1    REG32(I2C1_BASE + 0x14)
#define I2C1_SR2    REG32(I2C1_BASE + 0x18)
#define I2C1_CCR    REG32(I2C1_BASE + 0x1C)
#define I2C1_TRISE  REG32(I2C1_BASE + 0x20)
#define I2C_CR1_PE     (1UL << 0)
#define I2C_CR1_START  (1UL << 8)
#define I2C_CR1_STOP   (1UL << 9)
#define I2C_CR1_SWRST  (1UL << 15)
#define I2C_SR1_SB     (1UL << 0)
#define I2C_SR1_ADDR   (1UL << 1)
#define I2C_SR1_BTF    (1UL << 2)
#define I2C_SR1_TXE    (1UL << 7)
#define I2C_SR1_BERR   (1UL << 8)
#define I2C_SR1_ARLO   (1UL << 9)
#define I2C_SR1_AF     (1UL << 10)
#define I2C_SR2_BUSY   (1UL << 1)

/* ---------------- GPIO (RM0368 §8.4) ---------------- */
typedef struct {
    volatile uint32_t MODER;   /* 0x00 */
    volatile uint32_t OTYPER;  /* 0x04 */
    volatile uint32_t OSPEEDR; /* 0x08 */
    volatile uint32_t PUPDR;   /* 0x0C */
    volatile uint32_t IDR;     /* 0x10 */
    volatile uint32_t ODR;     /* 0x14 */
    volatile uint32_t BSRR;    /* 0x18 */
    volatile uint32_t LCKR;    /* 0x1C */
    volatile uint32_t AFR[2];  /* 0x20, 0x24 */
} GPIO_TypeDef;

#define GPIOA ((GPIO_TypeDef *)0x40020000UL)
#define GPIOB ((GPIO_TypeDef *)0x40020400UL)
#define GPIOC ((GPIO_TypeDef *)0x40020800UL)

#define GPIO_MODE_INPUT  0u
#define GPIO_MODE_OUTPUT 1u
#define GPIO_MODE_AF     2u
#define GPIO_MODE_ANALOG 3u

#define GPIO_PULL_NONE 0u
#define GPIO_PULL_UP   1u
#define GPIO_PULL_DOWN 2u

/* ---------------- USART2 (RM0368 §19.6) ---------------- */
#define USART2_BASE 0x40004400UL
#define USART2_SR   REG32(USART2_BASE + 0x00)
#define USART2_DR   REG32(USART2_BASE + 0x04)
#define USART2_BRR  REG32(USART2_BASE + 0x08)
#define USART2_CR1  REG32(USART2_BASE + 0x0C)
#define USART_SR_TXE  (1UL << 7)
#define USART_CR1_UE  (1UL << 13)
#define USART_CR1_TE  (1UL << 3)

/* ---------------- Cortex-M4 core ---------------- */
#define SYSTICK_CTRL  REG32(0xE000E010UL)
#define SYSTICK_LOAD  REG32(0xE000E014UL)
#define SYSTICK_VAL   REG32(0xE000E018UL)

#define SCB_CPACR     REG32(0xE000ED88UL)
#define SCB_AIRCR     REG32(0xE000ED0CUL)

#define CORE_DEMCR    REG32(0xE000EDFCUL)
#define DWT_CTRL      REG32(0xE0001000UL)
#define DWT_CYCCNT    REG32(0xE0001004UL)

/* ---------------- Device identification (RM0368 §23.6.1, §24.1) ---------------- */
#define DBGMCU_IDCODE REG32(0xE0042000UL)  /* DEV_ID[11:0] = 0x433 for F401xD/E */
#define FLASH_SIZE_KB REG16(0x1FFF7A22UL)  /* flash size in Kbytes */

#endif /* STM32F401_REGS_H */
