    .syntax unified
    .cpu cortex-m33
    .fpu softvfp
    .thumb

    .section .isr_vector, "a", %progbits
    .align 2
    .global __isr_vector
    .global g_pfnVectors
__isr_vector:
g_pfnVectors:
    .word __StackTop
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
    .word WWDG_IRQHandler                  /* 0 */
    .word PWR_PVD_IRQHandler               /* 1 */
    .word RTC_IRQHandler                   /* 2 */
    .word TAMP_IRQHandler                  /* 3 */
    .word RAMCFG_IRQHandler                /* 4 */
    .word FLASH_IRQHandler                 /* 5 */
    .word RCC_IRQHandler                   /* 6 */
    .word EXTI0_IRQHandler                 /* 7 */
    .word EXTI1_IRQHandler                 /* 8 */
    .word EXTI2_IRQHandler                 /* 9 */
    .word EXTI3_IRQHandler                 /* 10 */
    .word EXTI4_IRQHandler                 /* 11 */
    .word EXTI5_IRQHandler                 /* 12 */
    .word EXTI6_IRQHandler                 /* 13 */
    .word EXTI7_IRQHandler                 /* 14 */
    .word EXTI8_IRQHandler                 /* 15 */
    .word EXTI9_IRQHandler                 /* 16 */
    .word EXTI10_IRQHandler                /* 17 */
    .word EXTI11_IRQHandler                /* 18 */
    .word EXTI12_IRQHandler                /* 19 */
    .word EXTI13_IRQHandler                /* 20 */
    .word EXTI14_IRQHandler                /* 21 */
    .word EXTI15_IRQHandler                /* 22 */
    .word LPDMA1_CH0_IRQHandler            /* 23 */
    .word LPDMA1_CH1_IRQHandler            /* 24 */
    .word LPDMA1_CH2_IRQHandler            /* 25 */
    .word LPDMA1_CH3_IRQHandler            /* 26 */
    .word LPDMA1_CH4_IRQHandler            /* 27 */
    .word LPDMA1_CH5_IRQHandler            /* 28 */
    .word LPDMA1_CH6_IRQHandler            /* 29 */
    .word LPDMA1_CH7_IRQHandler            /* 30 */
    .word IWDG_IRQHandler                  /* 31 */
    .word ADC1_IRQHandler                  /* 32 */
    .word ADC2_IRQHandler                  /* 33 */
    .word FDCAN1_IT0_IRQHandler            /* 34 */
    .word FDCAN1_IT1_IRQHandler            /* 35 */
    .word TIM1_BRK_TERR_IERR_IRQHandler    /* 36 */
    .word TIM1_UPD_IRQHandler              /* 37 */
    .word TIM1_TRGI_COM_DIR_IDX_IRQHandler /* 38 */
    .word TIM1_CC_IRQHandler               /* 39 */
    .word TIM2_IRQHandler                  /* 40 */
    .word TIM5_IRQHandler                  /* 41 */
    .word TIM6_IRQHandler                  /* 42 */
    .word TIM7_IRQHandler                  /* 43 */
    .word I2C1_EV_IRQHandler               /* 44 */
    .word I2C1_ERR_IRQHandler              /* 45 */
    .word I3C1_EV_IRQHandler               /* 46 */
    .word I3C1_ERR_IRQHandler              /* 47 */
    .word SPI1_IRQHandler                  /* 48 */
    .word SPI2_IRQHandler                  /* 49 */
    .word SPI3_IRQHandler                  /* 50 */
    .word USART1_IRQHandler                /* 51 */
    .word USART2_IRQHandler                /* 52 */
    .word USART3_IRQHandler                /* 53 */
    .word UART4_IRQHandler                 /* 54 */
    .word UART5_IRQHandler                 /* 55 */
    .word LPUART1_IRQHandler               /* 56 */
    .word LPTIM1_IRQHandler                /* 57 */
    .word TIM12_IRQHandler                 /* 58 */
    .word TIM15_IRQHandler                 /* 59 */
    .word TIM16_IRQHandler                 /* 60 */
    .word TIM17_IRQHandler                 /* 61 */
    .word USB_DRD_FS_IRQHandler            /* 62 */
    .word CRS_IRQHandler                   /* 63 */
    .word RNG_IRQHandler                   /* 64 */
    .word FPU_IRQHandler                   /* 65 */
    .word ICACHE_IRQHandler                /* 66 */
    .word CORDIC_IRQHandler                /* 67 */
    .word AES_IRQHandler                   /* 68 */
    .word HASH_IRQHandler                  /* 69 */
    .word I2C2_EV_IRQHandler               /* 70 */
    .word I2C2_ERR_IRQHandler              /* 71 */
    .word TIM8_BRK_TERR_IERR_IRQHandler    /* 72 */
    .word TIM8_UPD_IRQHandler              /* 73 */
    .word TIM8_TRGI_COM_DIR_IDX_IRQHandler /* 74 */
    .word TIM8_CC_IRQHandler               /* 75 */
    .word COMP1_IRQHandler                 /* 76 */
    .word DAC1_IRQHandler                  /* 77 */
    .word LPDMA2_CH0_IRQHandler            /* 78 */
    .word LPDMA2_CH1_IRQHandler            /* 79 */
    .word LPDMA2_CH2_IRQHandler            /* 80 */
    .word LPDMA2_CH3_IRQHandler            /* 81 */
    .word LPDMA2_CH4_IRQHandler            /* 82 */
    .word LPDMA2_CH5_IRQHandler            /* 83 */
    .word LPDMA2_CH6_IRQHandler            /* 84 */
    .word LPDMA2_CH7_IRQHandler            /* 85 */
    .word FDCAN2_IT0_IRQHandler            /* 86 */
    .word FDCAN2_IT1_IRQHandler            /* 87 */
    .word 0                                /* 88 */
    .word TIM3_IRQHandler                  /* 89 */
    .word TIM4_IRQHandler                  /* 90 */
    .word XSPI1_IRQHandler                 /* 91 */
    .word SAES_IRQHandler                  /* 92 */
    .word PKA_IRQHandler                   /* 93 */
    .word ETH1_IRQHandler                  /* 94 */
    .word ETH1_WKUP_IRQHandler             /* 95 */
    .word USART6_IRQHandler                /* 96 */
    .word UART7_IRQHandler                 /* 97 */
    .word ADC3_IRQHandler                  /* 98 */

    .section .text.Reset_Handler
    .global Reset_Handler
    .type Reset_Handler, %function
Reset_Handler:
    /* Relocate vector table to app base (0x08008000 behind TinyUF2) */
    ldr r0, =0xE000ED08
    ldr r1, =__isr_vector
    str r1, [r0]
    dsb
    isb

    /* Set MSP to top of SRAM */
    ldr r0, =__StackTop
    msr msp, r0

    /* Copy .data from FLASH to RAM */
    ldr r0, =__data_start__
    ldr r1, =__data_end__
    ldr r2, =__etext
1:
    cmp r0, r1
    bcs 2f
    ldr r3, [r2], #4
    str r3, [r0], #4
    b 1b
2:
    /* Zero .bss */
    ldr r0, =__bss_start__
    ldr r1, =__bss_end__
    movs r2, #0
3:
    cmp r0, r1
    bcs 4f
    str r2, [r0], #4
    b 3b
4:
    bl SystemInit
    bl __libc_init_array
    bl main
5:
    wfi
    b 5b

    .section .text.Default_Handler, "ax", %progbits
    .global Default_Handler
    .type Default_Handler, %function
Default_Handler:
    b Default_Handler

    .macro def_irq handler
    .weak \handler
    .thumb_set \handler, Default_Handler
    .endm

    def_irq NMI_Handler
    def_irq HardFault_Handler
    def_irq MemManage_Handler
    def_irq BusFault_Handler
    def_irq UsageFault_Handler
    def_irq SVC_Handler
    def_irq DebugMon_Handler
    def_irq PendSV_Handler
    def_irq SysTick_Handler
    def_irq WWDG_IRQHandler
    def_irq PWR_PVD_IRQHandler
    def_irq RTC_IRQHandler
    def_irq TAMP_IRQHandler
    def_irq RAMCFG_IRQHandler
    def_irq FLASH_IRQHandler
    def_irq RCC_IRQHandler
    def_irq EXTI0_IRQHandler
    def_irq EXTI1_IRQHandler
    def_irq EXTI2_IRQHandler
    def_irq EXTI3_IRQHandler
    def_irq EXTI4_IRQHandler
    def_irq EXTI5_IRQHandler
    def_irq EXTI6_IRQHandler
    def_irq EXTI7_IRQHandler
    def_irq EXTI8_IRQHandler
    def_irq EXTI9_IRQHandler
    def_irq EXTI10_IRQHandler
    def_irq EXTI11_IRQHandler
    def_irq EXTI12_IRQHandler
    def_irq EXTI13_IRQHandler
    def_irq EXTI14_IRQHandler
    def_irq EXTI15_IRQHandler
    def_irq LPDMA1_CH0_IRQHandler
    def_irq LPDMA1_CH1_IRQHandler
    def_irq LPDMA1_CH2_IRQHandler
    def_irq LPDMA1_CH3_IRQHandler
    def_irq LPDMA1_CH4_IRQHandler
    def_irq LPDMA1_CH5_IRQHandler
    def_irq LPDMA1_CH6_IRQHandler
    def_irq LPDMA1_CH7_IRQHandler
    def_irq IWDG_IRQHandler
    def_irq ADC1_IRQHandler
    def_irq ADC2_IRQHandler
    def_irq FDCAN1_IT0_IRQHandler
    def_irq FDCAN1_IT1_IRQHandler
    def_irq TIM1_BRK_TERR_IERR_IRQHandler
    def_irq TIM1_UPD_IRQHandler
    def_irq TIM1_TRGI_COM_DIR_IDX_IRQHandler
    def_irq TIM1_CC_IRQHandler
    def_irq TIM2_IRQHandler
    def_irq TIM5_IRQHandler
    def_irq TIM6_IRQHandler
    def_irq TIM7_IRQHandler
    def_irq I2C1_EV_IRQHandler
    def_irq I2C1_ERR_IRQHandler
    def_irq I3C1_EV_IRQHandler
    def_irq I3C1_ERR_IRQHandler
    def_irq SPI1_IRQHandler
    def_irq SPI2_IRQHandler
    def_irq SPI3_IRQHandler
    def_irq USART1_IRQHandler
    def_irq USART2_IRQHandler
    def_irq USART3_IRQHandler
    def_irq UART4_IRQHandler
    def_irq UART5_IRQHandler
    def_irq LPUART1_IRQHandler
    def_irq LPTIM1_IRQHandler
    def_irq TIM12_IRQHandler
    def_irq TIM15_IRQHandler
    def_irq TIM16_IRQHandler
    def_irq TIM17_IRQHandler
    def_irq USB_DRD_FS_IRQHandler
    def_irq CRS_IRQHandler
    def_irq RNG_IRQHandler
    def_irq FPU_IRQHandler
    def_irq ICACHE_IRQHandler
    def_irq CORDIC_IRQHandler
    def_irq AES_IRQHandler
    def_irq HASH_IRQHandler
    def_irq I2C2_EV_IRQHandler
    def_irq I2C2_ERR_IRQHandler
    def_irq TIM8_BRK_TERR_IERR_IRQHandler
    def_irq TIM8_UPD_IRQHandler
    def_irq TIM8_TRGI_COM_DIR_IDX_IRQHandler
    def_irq TIM8_CC_IRQHandler
    def_irq COMP1_IRQHandler
    def_irq DAC1_IRQHandler
    def_irq LPDMA2_CH0_IRQHandler
    def_irq LPDMA2_CH1_IRQHandler
    def_irq LPDMA2_CH2_IRQHandler
    def_irq LPDMA2_CH3_IRQHandler
    def_irq LPDMA2_CH4_IRQHandler
    def_irq LPDMA2_CH5_IRQHandler
    def_irq LPDMA2_CH6_IRQHandler
    def_irq LPDMA2_CH7_IRQHandler
    def_irq FDCAN2_IT0_IRQHandler
    def_irq FDCAN2_IT1_IRQHandler
    def_irq TIM3_IRQHandler
    def_irq TIM4_IRQHandler
    def_irq XSPI1_IRQHandler
    def_irq SAES_IRQHandler
    def_irq PKA_IRQHandler
    def_irq ETH1_IRQHandler
    def_irq ETH1_WKUP_IRQHandler
    def_irq USART6_IRQHandler
    def_irq UART7_IRQHandler
    def_irq ADC3_IRQHandler
