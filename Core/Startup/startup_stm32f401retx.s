/**
 * startup_stm32f401retx.s - STM32F401RE startup in the STM32CubeIDE layout.
 *
 * Sets the stack, calls SystemInit, copies .data from flash, zeroes .bss,
 * runs static constructors (__libc_init_array) and calls main.
 * Every interrupt handler is a weak alias of Default_Handler, so any of them
 * can be overridden by defining a C function with the same name
 * (this project defines SysTick_Handler in board.c).
 */
  .syntax unified
  .cpu cortex-m4
  .fpu softvfp
  .thumb

.global g_pfnVectors
.global Default_Handler

.word _sidata
.word _sdata
.word _edata
.word _sbss
.word _ebss

  .section .text.Reset_Handler
  .weak Reset_Handler
  .type Reset_Handler, %function
Reset_Handler:
  ldr   r0, =_estack
  mov   sp, r0
  bl    SystemInit

/* copy the data segment initialisers from flash to SRAM */
  ldr r0, =_sdata
  ldr r1, =_edata
  ldr r2, =_sidata
  movs r3, #0
  b LoopCopyDataInit
CopyDataInit:
  ldr r4, [r2, r3]
  str r4, [r0, r3]
  adds r3, r3, #4
LoopCopyDataInit:
  adds r4, r0, r3
  cmp r4, r1
  bcc CopyDataInit

/* zero fill the bss segment */
  ldr r2, =_sbss
  ldr r4, =_ebss
  movs r3, #0
  b LoopFillZerobss
FillZerobss:
  str  r3, [r2]
  adds r2, r2, #4
LoopFillZerobss:
  cmp r2, r4
  bcc FillZerobss

  bl __libc_init_array
  bl main
  bx lr
.size Reset_Handler, .-Reset_Handler

  .section .text.Default_Handler,"ax",%progbits
Default_Handler:
Infinite_Loop:
  b Infinite_Loop
  .size Default_Handler, .-Default_Handler

/* ------------------------------------------------------------------
 * Vector table (RM0368 Table 38). 16 core entries + 85 IRQs.
 * ------------------------------------------------------------------ */
  .section .isr_vector,"a",%progbits
  .type g_pfnVectors, %object
g_pfnVectors:
  .word _estack
  .word Reset_Handler
  .word NMI_Handler
  .word HardFault_Handler
  .word MemManage_Handler
  .word BusFault_Handler
  .word UsageFault_Handler
  .word 0
  .word 0
  .word 0
  .word 0
  .word SVC_Handler
  .word DebugMon_Handler
  .word 0
  .word PendSV_Handler
  .word SysTick_Handler
  .word WWDG_IRQHandler                  /* 0  */
  .word PVD_IRQHandler                   /* 1  */
  .word TAMP_STAMP_IRQHandler            /* 2  */
  .word RTC_WKUP_IRQHandler              /* 3  */
  .word FLASH_IRQHandler                 /* 4  */
  .word RCC_IRQHandler                   /* 5  */
  .word EXTI0_IRQHandler                 /* 6  */
  .word EXTI1_IRQHandler                 /* 7  */
  .word EXTI2_IRQHandler                 /* 8  */
  .word EXTI3_IRQHandler                 /* 9  */
  .word EXTI4_IRQHandler                 /* 10 */
  .word DMA1_Stream0_IRQHandler          /* 11 */
  .word DMA1_Stream1_IRQHandler          /* 12 */
  .word DMA1_Stream2_IRQHandler          /* 13 */
  .word DMA1_Stream3_IRQHandler          /* 14 */
  .word DMA1_Stream4_IRQHandler          /* 15 */
  .word DMA1_Stream5_IRQHandler          /* 16 */
  .word DMA1_Stream6_IRQHandler          /* 17 */
  .word ADC_IRQHandler                   /* 18 */
  .word 0                                /* 19 */
  .word 0                                /* 20 */
  .word 0                                /* 21 */
  .word 0                                /* 22 */
  .word EXTI9_5_IRQHandler               /* 23 */
  .word TIM1_BRK_TIM9_IRQHandler         /* 24 */
  .word TIM1_UP_TIM10_IRQHandler         /* 25 */
  .word TIM1_TRG_COM_TIM11_IRQHandler    /* 26 */
  .word TIM1_CC_IRQHandler               /* 27 */
  .word TIM2_IRQHandler                  /* 28 */
  .word TIM3_IRQHandler                  /* 29 */
  .word TIM4_IRQHandler                  /* 30 */
  .word I2C1_EV_IRQHandler               /* 31 */
  .word I2C1_ER_IRQHandler               /* 32 */
  .word I2C2_EV_IRQHandler               /* 33 */
  .word I2C2_ER_IRQHandler               /* 34 */
  .word SPI1_IRQHandler                  /* 35 */
  .word SPI2_IRQHandler                  /* 36 */
  .word USART1_IRQHandler                /* 37 */
  .word USART2_IRQHandler                /* 38 */
  .word 0                                /* 39 */
  .word EXTI15_10_IRQHandler             /* 40 */
  .word RTC_Alarm_IRQHandler             /* 41 */
  .word OTG_FS_WKUP_IRQHandler           /* 42 */
  .word 0                                /* 43 */
  .word 0                                /* 44 */
  .word 0                                /* 45 */
  .word 0                                /* 46 */
  .word DMA1_Stream7_IRQHandler          /* 47 */
  .word 0                                /* 48 */
  .word SDIO_IRQHandler                  /* 49 */
  .word TIM5_IRQHandler                  /* 50 */
  .word SPI3_IRQHandler                  /* 51 */
  .word 0                                /* 52 */
  .word 0                                /* 53 */
  .word 0                                /* 54 */
  .word 0                                /* 55 */
  .word DMA2_Stream0_IRQHandler          /* 56 */
  .word DMA2_Stream1_IRQHandler          /* 57 */
  .word DMA2_Stream2_IRQHandler          /* 58 */
  .word DMA2_Stream3_IRQHandler          /* 59 */
  .word DMA2_Stream4_IRQHandler          /* 60 */
  .word 0                                /* 61 */
  .word 0                                /* 62 */
  .word 0                                /* 63 */
  .word 0                                /* 64 */
  .word 0                                /* 65 */
  .word 0                                /* 66 */
  .word OTG_FS_IRQHandler                /* 67 */
  .word DMA2_Stream5_IRQHandler          /* 68 */
  .word DMA2_Stream6_IRQHandler          /* 69 */
  .word DMA2_Stream7_IRQHandler          /* 70 */
  .word USART6_IRQHandler                /* 71 */
  .word I2C3_EV_IRQHandler               /* 72 */
  .word I2C3_ER_IRQHandler               /* 73 */
  .word 0                                /* 74 */
  .word 0                                /* 75 */
  .word 0                                /* 76 */
  .word 0                                /* 77 */
  .word 0                                /* 78 */
  .word 0                                /* 79 */
  .word 0                                /* 80 */
  .word FPU_IRQHandler                   /* 81 */
  .word 0                                /* 82 */
  .word 0                                /* 83 */
  .word SPI4_IRQHandler                  /* 84 */
  .size g_pfnVectors, .-g_pfnVectors

/* weak aliases: override any of these by defining the function in C */
  .macro weak_handler name
  .weak \name
  .thumb_set \name, Default_Handler
  .endm

  weak_handler NMI_Handler
  weak_handler HardFault_Handler
  weak_handler MemManage_Handler
  weak_handler BusFault_Handler
  weak_handler UsageFault_Handler
  weak_handler SVC_Handler
  weak_handler DebugMon_Handler
  weak_handler PendSV_Handler
  weak_handler SysTick_Handler
  weak_handler WWDG_IRQHandler
  weak_handler PVD_IRQHandler
  weak_handler TAMP_STAMP_IRQHandler
  weak_handler RTC_WKUP_IRQHandler
  weak_handler FLASH_IRQHandler
  weak_handler RCC_IRQHandler
  weak_handler EXTI0_IRQHandler
  weak_handler EXTI1_IRQHandler
  weak_handler EXTI2_IRQHandler
  weak_handler EXTI3_IRQHandler
  weak_handler EXTI4_IRQHandler
  weak_handler DMA1_Stream0_IRQHandler
  weak_handler DMA1_Stream1_IRQHandler
  weak_handler DMA1_Stream2_IRQHandler
  weak_handler DMA1_Stream3_IRQHandler
  weak_handler DMA1_Stream4_IRQHandler
  weak_handler DMA1_Stream5_IRQHandler
  weak_handler DMA1_Stream6_IRQHandler
  weak_handler ADC_IRQHandler
  weak_handler EXTI9_5_IRQHandler
  weak_handler TIM1_BRK_TIM9_IRQHandler
  weak_handler TIM1_UP_TIM10_IRQHandler
  weak_handler TIM1_TRG_COM_TIM11_IRQHandler
  weak_handler TIM1_CC_IRQHandler
  weak_handler TIM2_IRQHandler
  weak_handler TIM3_IRQHandler
  weak_handler TIM4_IRQHandler
  weak_handler I2C1_EV_IRQHandler
  weak_handler I2C1_ER_IRQHandler
  weak_handler I2C2_EV_IRQHandler
  weak_handler I2C2_ER_IRQHandler
  weak_handler SPI1_IRQHandler
  weak_handler SPI2_IRQHandler
  weak_handler USART1_IRQHandler
  weak_handler USART2_IRQHandler
  weak_handler EXTI15_10_IRQHandler
  weak_handler RTC_Alarm_IRQHandler
  weak_handler OTG_FS_WKUP_IRQHandler
  weak_handler DMA1_Stream7_IRQHandler
  weak_handler SDIO_IRQHandler
  weak_handler TIM5_IRQHandler
  weak_handler SPI3_IRQHandler
  weak_handler DMA2_Stream0_IRQHandler
  weak_handler DMA2_Stream1_IRQHandler
  weak_handler DMA2_Stream2_IRQHandler
  weak_handler DMA2_Stream3_IRQHandler
  weak_handler DMA2_Stream4_IRQHandler
  weak_handler OTG_FS_IRQHandler
  weak_handler DMA2_Stream5_IRQHandler
  weak_handler DMA2_Stream6_IRQHandler
  weak_handler DMA2_Stream7_IRQHandler
  weak_handler USART6_IRQHandler
  weak_handler I2C3_EV_IRQHandler
  weak_handler I2C3_ER_IRQHandler
  weak_handler FPU_IRQHandler
  weak_handler SPI4_IRQHandler
