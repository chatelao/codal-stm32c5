#include "STM32C5Analog.h"

namespace codal {

STM32C5Comparator stm32c5Comparator(3300);

STM32C5Comparator::STM32C5Comparator(uint32_t vrefMv)
    : irqCb(nullptr), irqEdge(0), vrefMv(vrefMv) {}

void STM32C5Comparator::ensureDacEnabled() {
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_DAC1);
    if ((DAC1->CR & DAC_CR_EN1) == 0U) {
        /* Enable DAC1 Channel 1 in software-updated mode (no external trigger) */
        DAC1->CR &= ~(DAC_CR_TEN1 | DAC_CR_TSEL1);
        DAC1->CR |= DAC_CR_EN1;
    }
}

int STM32C5Comparator::start(int channel, int refSource, int filter, bool inverted) {
    if (channel != 0)
        return DEVICE_INVALID_PARAMETER;

    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_COMP12);

    /* Configure IN+ pin PA0 (D0/A0) as analog input */
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_0, LL_GPIO_MODE_ANALOG);
    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_0, LL_GPIO_PULL_NO);

    uint32_t inmsel;
    switch (refSource) {
    case 0: /* ComparatorReference.ExternalPin -> PA1 (D1/A1) */
        LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_ANALOG);
        LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_1, LL_GPIO_PULL_NO);
        inmsel = LL_COMP_INPUT_MINUS_IO1;
        break;
    case 1: /* ComparatorReference.InternalVRef (~1.2V) */
        inmsel = LL_COMP_INPUT_MINUS_VREFINT;
        break;
    case 2: /* ComparatorReference.InternalDAC -> DAC1_CH1 */
    default:
        ensureDacEnabled();
        inmsel = LL_COMP_INPUT_MINUS_DAC1_CH1;
        break;
    }

    uint32_t hyst;
    switch (filter) {
    case 1:
        hyst = LL_COMP_HYSTERESIS_LOW;
        break;
    case 2:
        hyst = LL_COMP_HYSTERESIS_MEDIUM;
        break;
    case 3:
        hyst = LL_COMP_HYSTERESIS_HIGH;
        break;
    case 0:
    default:
        hyst = LL_COMP_HYSTERESIS_NONE;
        break;
    }

    /* Disable before reconfiguring, then program CFGR1 and enable */
    COMP1->CFGR1 &= ~COMP_CFGR1_EN;
    uint32_t cfgr1 = LL_COMP_INPUT_PLUS_IO1 | inmsel | hyst;
    if (inverted) {
        cfgr1 |= COMP_CFGR1_POLARITY;
    }
    if (irqCb && irqEdge != 0) {
        cfgr1 |= COMP_CFGR1_ITEN;
    }
    COMP1->CFGR1 = cfgr1;
    COMP1->CFGR1 |= COMP_CFGR1_EN;
    return DEVICE_OK;
}

int STM32C5Comparator::setThresholdMv(int channel, int millivolts) {
    if (channel != 0)
        return DEVICE_INVALID_PARAMETER;
    if (millivolts < 0)
        millivolts = 0;
    if ((uint32_t)millivolts > vrefMv)
        millivolts = (int)vrefMv;

    ensureDacEnabled();
    /* 12-bit right-aligned DAC1_CH1 output (0..4095 -> 0..vrefMv) */
    uint32_t code = ((uint32_t)millivolts * 4095UL + (vrefMv / 2UL)) / vrefMv;
    if (code > 4095UL)
        code = 4095UL;
    DAC1->DHR12R1 = code;
    return DEVICE_OK;
}

int STM32C5Comparator::stop(int channel) {
    if (channel != 0)
        return DEVICE_INVALID_PARAMETER;
    COMP1->CFGR1 &= ~(COMP_CFGR1_EN | COMP_CFGR1_ITEN);
    COMP1->ICFR = COMP_ICFR_CC1IF;
    NVIC_DisableIRQ(COMP1_IRQn);
    irqCb = nullptr;
    irqEdge = 0;
    return DEVICE_OK;
}

bool STM32C5Comparator::getOutput(int channel) {
    if (channel != 0)
        return false;
    return (COMP1->SR & COMP_SR_C1VAL) != 0U;
}

int STM32C5Comparator::enableInterrupt(int channel, int edge, void (*cb)(int channel, bool state)) {
    if (channel != 0)
        return DEVICE_INVALID_PARAMETER;
    irqCb = cb;
    irqEdge = edge;
    COMP1->ICFR = COMP_ICFR_CC1IF;
    if (cb && edge != 0) {
        COMP1->CFGR1 |= COMP_CFGR1_ITEN;
        NVIC_SetPriority(COMP1_IRQn, 2);
        NVIC_EnableIRQ(COMP1_IRQn);
    } else {
        COMP1->CFGR1 &= ~COMP_CFGR1_ITEN;
        NVIC_DisableIRQ(COMP1_IRQn);
    }
    return DEVICE_OK;
}

void STM32C5Comparator::handleIRQ() {
    if (COMP1->SR & COMP_SR_C1IF) {
        COMP1->ICFR = COMP_ICFR_CC1IF;
        bool state = (COMP1->SR & COMP_SR_C1VAL) != 0U;
        if (irqCb) {
            bool match = (irqEdge == 3) || (irqEdge == 1 && state) || (irqEdge == 2 && !state);
            if (match) {
                irqCb(0, state);
            }
        }
    }
}

} // namespace codal

extern "C" void COMP1_IRQHandler(void) {
    codal::stm32c5Comparator.handleIRQ();
}
