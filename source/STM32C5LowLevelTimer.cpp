#include "STM32C5LowLevelTimer.h"
#include "platform_includes.h"

namespace codal {

static STM32C5LowLevelTimer *tim5Instance = nullptr;

extern "C" void TIM5_IRQHandler(void) {
    uint32_t sr = TIM5->SR;
    if (sr & TIM_SR_CC1IF) {
        TIM5->SR = ~TIM_SR_CC1IF;
        if (tim5Instance && tim5Instance->timer_pointer) {
            tim5Instance->timer_pointer(0x01);
        }
    }
    if (sr & TIM_SR_CC2IF) {
        TIM5->SR = ~TIM_SR_CC2IF;
        if (tim5Instance && tim5Instance->timer_pointer) {
            tim5Instance->timer_pointer(0x02);
        }
    }
    if (sr & TIM_SR_CC3IF) {
        TIM5->SR = ~TIM_SR_CC3IF;
        if (tim5Instance && tim5Instance->timer_pointer) {
            tim5Instance->timer_pointer(0x04);
        }
    }
    if (sr & TIM_SR_CC4IF) {
        TIM5->SR = ~TIM_SR_CC4IF;
        if (tim5Instance && tim5Instance->timer_pointer) {
            tim5Instance->timer_pointer(0x08);
        }
    }
}

STM32C5LowLevelTimer::STM32C5LowLevelTimer()
    : LowLevelTimer(4), clockSpeedKHz(1000) {
    tim5Instance = this;
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM5);

    TIM5->CR1 = 0;
    extern uint32_t SystemCoreClock;
    uint32_t psc = SystemCoreClock / (clockSpeedKHz * 1000UL);
    TIM5->PSC = (psc > 0) ? (psc - 1) : 0;
    TIM5->ARR = 0xFFFFFFFFUL;
    TIM5->EGR = TIM_EGR_UG;
    TIM5->SR = 0;

    NVIC_SetPriority(TIM5_IRQn, 2);
}

int STM32C5LowLevelTimer::enable() {
    TIM5->CR1 |= TIM_CR1_CEN;
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::enableIRQ() {
    NVIC_EnableIRQ(TIM5_IRQn);
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::disable() {
    TIM5->CR1 &= ~TIM_CR1_CEN;
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::disableIRQ() {
    NVIC_DisableIRQ(TIM5_IRQn);
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::reset() {
    TIM5->CNT = 0;
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::setMode(TimerMode) {
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::setCompare(uint8_t channel, uint32_t value) {
    switch (channel) {
        case 0:
            TIM5->CCR1 = value;
            TIM5->SR = ~TIM_SR_CC1IF;
            TIM5->DIER |= TIM_DIER_CC1IE;
            return DEVICE_OK;
        case 1:
            TIM5->CCR2 = value;
            TIM5->SR = ~TIM_SR_CC2IF;
            TIM5->DIER |= TIM_DIER_CC2IE;
            return DEVICE_OK;
        case 2:
            TIM5->CCR3 = value;
            TIM5->SR = ~TIM_SR_CC3IF;
            TIM5->DIER |= TIM_DIER_CC3IE;
            return DEVICE_OK;
        case 3:
            TIM5->CCR4 = value;
            TIM5->SR = ~TIM_SR_CC4IF;
            TIM5->DIER |= TIM_DIER_CC4IE;
            return DEVICE_OK;
        default:
            return DEVICE_INVALID_PARAMETER;
    }
}

int STM32C5LowLevelTimer::offsetCompare(uint8_t channel, uint32_t value) {
    switch (channel) {
        case 0: return setCompare(0, TIM5->CCR1 + value);
        case 1: return setCompare(1, TIM5->CCR2 + value);
        case 2: return setCompare(2, TIM5->CCR3 + value);
        case 3: return setCompare(3, TIM5->CCR4 + value);
        default: return DEVICE_INVALID_PARAMETER;
    }
}

int STM32C5LowLevelTimer::clearCompare(uint8_t channel) {
    switch (channel) {
        case 0: TIM5->DIER &= ~TIM_DIER_CC1IE; TIM5->SR = ~TIM_SR_CC1IF; return DEVICE_OK;
        case 1: TIM5->DIER &= ~TIM_DIER_CC2IE; TIM5->SR = ~TIM_SR_CC2IF; return DEVICE_OK;
        case 2: TIM5->DIER &= ~TIM_DIER_CC3IE; TIM5->SR = ~TIM_SR_CC3IF; return DEVICE_OK;
        case 3: TIM5->DIER &= ~TIM_DIER_CC4IE; TIM5->SR = ~TIM_SR_CC4IF; return DEVICE_OK;
        default: return DEVICE_INVALID_PARAMETER;
    }
}

uint32_t STM32C5LowLevelTimer::captureCounter() {
    return TIM5->CNT;
}

int STM32C5LowLevelTimer::setClockSpeed(uint32_t speedKHz) {
    if (speedKHz == 0) return DEVICE_INVALID_PARAMETER;
    clockSpeedKHz = speedKHz;
    extern uint32_t SystemCoreClock;
    uint32_t psc = SystemCoreClock / (clockSpeedKHz * 1000UL);
    TIM5->PSC = (psc > 0) ? (psc - 1) : 0;
    TIM5->EGR = TIM_EGR_UG;
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::setBitMode(TimerBitMode) {
    return DEVICE_OK;
}

int STM32C5LowLevelTimer::setIRQPriority(int priority) {
    NVIC_SetPriority(TIM5_IRQn, (uint32_t)priority);
    return DEVICE_OK;
}

} // namespace codal
