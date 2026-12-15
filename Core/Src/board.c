/*
 * board.c - clocks, SysTick time base, GPIO helpers, LED, UART log, reset.
 */
#include "board.h"
#include "gpio.h"
#include "config.h"
#include "stm32f401_regs.h"

static volatile uint32_t g_ms;

/* Core/Startup/startup_stm32f401retx.s calls SystemInit before main. We stay on
 * the 16 MHz HSI reset clock, so nothing to do. Weak so another one wins. */
__attribute__((weak)) void SystemInit(void) { }

void SysTick_Handler(void) { g_ms++; }

uint32_t millis(void) { return g_ms; }

void delay_ms(uint32_t ms)
{
    uint32_t start = g_ms;
    while ((g_ms - start) < ms) { }
}

void delay_us(uint32_t us)
{
    uint32_t start = DWT_CYCCNT;
    uint32_t ticks = us * (CPU_HZ / 1000000UL);
    while ((DWT_CYCCNT - start) < ticks) { }
}

/* ---------- generic GPIO helpers (see gpio.h) ---------- */
void gpio_mode(const pin_t *p, uint32_t mode, uint32_t pull, int open_drain)
{
    uint32_t n = p->n;
    p->port->MODER   = (p->port->MODER   & ~(3UL << (2 * n))) | (mode << (2 * n));
    p->port->PUPDR   = (p->port->PUPDR   & ~(3UL << (2 * n))) | (pull << (2 * n));
    p->port->OSPEEDR = (p->port->OSPEEDR & ~(3UL << (2 * n))) | (1UL  << (2 * n)); /* medium */
    if (open_drain) p->port->OTYPER |=  (1UL << n);
    else            p->port->OTYPER &= ~(1UL << n);
}

/* ---------- LED LD2 on PA5 (Arduino D13) ---------- */
static const pin_t LED = { GPIOA, 5 };
void led_set(int on) { gpio_write(&LED, on); }

/* ---------- USART2 on PA2 (TX) -> ST-LINK virtual COM port ---------- */
static void uart_init(void)
{
    RCC_APB1ENR |= RCC_APB1ENR_USART2EN;
    /* PA2 -> AF7 (USART2_TX) */
    GPIOA->MODER  = (GPIOA->MODER & ~(3UL << 4)) | (GPIO_MODE_AF << 4);
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFUL << 8)) | (7UL << 8);
    USART2_BRR = (CPU_HZ + UART_BAUD / 2) / UART_BAUD;   /* oversampling by 16 */
    USART2_CR1 = USART_CR1_UE | USART_CR1_TE;
}

void log_str(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            while (!(USART2_SR & USART_SR_TXE)) { }
            USART2_DR = '\r';
        }
        while (!(USART2_SR & USART_SR_TXE)) { }
        USART2_DR = (uint8_t)*s++;
    }
}

/* ---------- identification ---------- */
uint16_t mcu_dev_id(void)   { return (uint16_t)(DBGMCU_IDCODE & 0xFFFu); }
uint16_t mcu_flash_kb(void) { return FLASH_SIZE_KB; }

void system_reset(void)
{
    log_str("[sys] software reset\n");
    __asm volatile ("dsb");
    SCB_AIRCR = (0x5FAUL << 16) | (1UL << 2);   /* VECTKEY | SYSRESETREQ */
    __asm volatile ("dsb");
    for (;;) { }
}

/* ---------- bring-up ---------- */
void board_init(void)
{
    /* Enable the FPU (harmless if unused; needed if built hard-float). */
    SCB_CPACR |= (0xFUL << 20);
    __asm volatile ("dsb\n isb");

    /* Cycle counter for microsecond delays. */
    CORE_DEMCR |= (1UL << 24);   /* TRCENA */
    DWT_CYCCNT = 0;
    DWT_CTRL  |= 1UL;            /* CYCCNTENA */

    /* 1 ms SysTick from the 16 MHz HSI (processor clock). */
    SYSTICK_LOAD = (CPU_HZ / 1000UL) - 1UL;
    SYSTICK_VAL  = 0;
    SYSTICK_CTRL = 0x7;          /* CLKSOURCE | TICKINT | ENABLE */

    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    (void)RCC_AHB1ENR;           /* short delay after enabling clocks */

    gpio_mode(&LED, GPIO_MODE_OUTPUT, GPIO_PULL_NONE, 0);
    led_set(0);
    uart_init();
}
