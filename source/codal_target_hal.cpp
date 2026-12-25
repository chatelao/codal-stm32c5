#include "platform_includes.h"
#include "CodalConfig.h"
#include "CodalFiber.h"
#include "codal_target_hal.h"
#include "XiaoSTM32C5.h"

extern uint32_t __end__;
extern uint32_t __StackTop;

struct STM32C5_TCB {
    uint32_t R0;
    uint32_t R1;
    uint32_t R2;
    uint32_t R3;
    uint32_t R4;
    uint32_t R5;
    uint32_t R6;
    uint32_t R7;
    uint32_t R8;
    uint32_t R9;
    uint32_t R10;
    uint32_t R11;
    uint32_t R12;
    uint32_t SP;
    uint32_t LR;
    uint32_t stack_base;
};

static uint32_t irq_nest_count = 0;

extern "C" {

PROCESSOR_WORD_TYPE codal_heap_start = (PROCESSOR_WORD_TYPE)&__end__;
uint32_t SystemCoreClock = 48000000UL;

void SystemInit(void) {
    /* Ensure vector table points at app base (0x08008000 behind TinyUF2) */
    extern const uint32_t __isr_vector[];
    SCB->VTOR = (uint32_t)__isr_vector;
}

void stm32c5_clock_init(void) {
    /* Set Flash latency for 144 MHz operation and enable 8 KB ICACHE */
    LL_FLASH_SetLatency(FLASH, LL_FLASH_LATENCY_4WS);
    while (LL_FLASH_GetLatency(FLASH) != LL_FLASH_LATENCY_4WS) {
    }
    LL_ICACHE_Enable(ICACHE);

    /* Enable 144 MHz internal HSIS for reliable Phase 1 bring-up */
    LL_RCC_HSIS_Enable();
    while (!LL_RCC_HSIS_IsReady()) {
    }

    /* Switch SYSCLK to 144 MHz HSIS */
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSIS);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSIS) {
    }

    SystemCoreClock = 144000000UL;

    /* Enable GPIO ports used by XIAO STM32C5 (A, B, C, E) */
    LL_AHB2_GRP1_EnableClock(
        LL_AHB2_GRP1_PERIPH_GPIOA |
        LL_AHB2_GRP1_PERIPH_GPIOB |
        LL_AHB2_GRP1_PERIPH_GPIOC |
        LL_AHB2_GRP1_PERIPH_GPIOE
    );

    /* Apply safe XIAO STM32C5 board-level pin defaults immediately at boot */
    xiao_stm32c5_board_init();
}

void stm32c5_debug_uart_init(uint32_t baud) {
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1);

    /* PA9 = USART1_TX (AF7), PA10 = USART1_RX (AF7) */
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_9, LL_GPIO_AF_7);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_9, LL_GPIO_SPEED_FREQ_HIGH);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_10, LL_GPIO_AF_7);
    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_10, LL_GPIO_PULL_UP);

    LL_USART_Disable(USART1);
    USART1->BRR = (SystemCoreClock + (baud / 2U)) / baud;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void stm32c5_debug_uart_putc(char c) {
    while (!LL_USART_IsActiveFlag_TXE_TXFNF(USART1)) {
    }
    LL_USART_TransmitData8(USART1, (uint8_t)c);
}

void stm32c5_debug_uart_puts(const char *s) {
    if (!s) return;
    while (*s) {
        stm32c5_debug_uart_putc(*s++);
    }
}

void target_enable_irq() {
    if (irq_nest_count > 0)
        irq_nest_count--;
    if (irq_nest_count == 0)
        __enable_irq();
}

void target_disable_irq() {
    __disable_irq();
    irq_nest_count++;
}

void target_enable_irqn(int32_t irqn) {
    NVIC_EnableIRQ((IRQn_Type)irqn);
}

void target_disable_irqn(int32_t irqn) {
    NVIC_DisableIRQ((IRQn_Type)irqn);
}

void target_reset() {
    NVIC_SystemReset();
}

void target_wait_for_event() {
    __WFI();
}

void target_wait(uint32_t milliseconds) {
    volatile uint32_t cycles = milliseconds * (SystemCoreClock / 4000U);
    while (cycles--) {
        __NOP();
    }
}

void target_wait_us(uint32_t us) {
    volatile uint32_t cycles = us * (SystemCoreClock / 4000000U);
    while (cycles--) {
        __NOP();
    }
}

int target_in_isr() {
    return (SCB->ICSR & SCB_ICSR_VECTACTIVE_Msk) != 0;
}

uint64_t target_get_serial() {
    volatile uint32_t *uid = (volatile uint32_t *)UID_BASE;
    uint32_t w0 = uid[0];
    uint32_t w1 = uid[1];
    uint32_t w2 = uid[2];
    return ((uint64_t)(w0 ^ w2) << 32) | w1;
}

int target_seed_random(uint32_t) {
    return 0;
}

int target_random(int max) {
    static uint32_t state = 0xC5A3C5A3U;
    state = state * 1664525U + 1013904223U;
    return max > 0 ? (int)(state % (uint32_t)max) : 0;
}

__attribute__((weak)) void target_panic(int statusCode) {
    __disable_irq();
    (void)statusCode;
    while (1) {
        __WFI();
    }
}

void target_scheduler_idle() {
    __WFI();
}

PROCESSOR_WORD_TYPE fiber_initial_stack_base() {
    return (PROCESSOR_WORD_TYPE)&__StackTop;
}

void *tcb_allocate() {
    return calloc(1, sizeof(STM32C5_TCB));
}

void tcb_configure_lr(void *tcb, PROCESSOR_WORD_TYPE lr) {
    ((STM32C5_TCB *)tcb)->LR = lr;
}

void tcb_configure_sp(void *tcb, PROCESSOR_WORD_TYPE sp) {
    ((STM32C5_TCB *)tcb)->SP = sp;
}

void tcb_configure_stack_base(void *tcb, PROCESSOR_WORD_TYPE stack_base) {
    ((STM32C5_TCB *)tcb)->stack_base = stack_base;
}

void tcb_configure_args(void *tcb, PROCESSOR_WORD_TYPE ep, PROCESSOR_WORD_TYPE cp, PROCESSOR_WORD_TYPE pm) {
    STM32C5_TCB *t = (STM32C5_TCB *)tcb;
    t->R0 = ep;
    t->R1 = cp;
    t->R2 = pm;
}

PROCESSOR_WORD_TYPE tcb_get_stack_base(void *tcb) {
    return ((STM32C5_TCB *)tcb)->stack_base;
}

PROCESSOR_WORD_TYPE tcb_get_sp(void *tcb) {
    return ((STM32C5_TCB *)tcb)->SP;
}

PROCESSOR_WORD_TYPE get_current_sp() {
    PROCESSOR_WORD_TYPE sp;
    __asm volatile("mov %0, sp" : "=r"(sp));
    return sp;
}

} /* extern "C" */
