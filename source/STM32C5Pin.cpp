#include "STM32C5Pin.h"
#include "CodalConfig.h"
#include "platform_includes.h"

namespace codal {

static bool adc1Initialized = false;

static void ensureAdc1Initialized() {
    if (adc1Initialized) return;
    adc1Initialized = true;

    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_ADC12);
    /* Select AHB clock / 4 as ADC clock kernel if needed, exit deep power down, enable regulator */
    ADC1->CR &= ~ADC_CR_DEEPPWD;
    ADC1->CR |= ADC_CR_ADVREGEN;
    for (volatile int i = 0; i < 2000; i++) {
        __NOP();
    }
    /* Single-ended calibration */
    ADC1->CR |= ADC_CR_ADCAL;
    while (ADC1->CR & ADC_CR_ADCAL) {
    }
    /* Enable ADC1 */
    ADC1->ISR = ADC_ISR_ADRDY;
    ADC1->CR |= ADC_CR_ADEN;
    while (!(ADC1->ISR & ADC_ISR_ADRDY)) {
    }
}

static int pinToAdcChannel(uint8_t port, uint8_t pin) {
    /* XIAO STM32C5: PA0=IN0, PA1=IN1, PA2=IN2, PA3=IN3, PA4=IN4 (BAT_READ) */
    if (port == 0 && pin <= 4) {
        return pin;
    }
    return -1;
}

static bool pinSupportsTimPwm(uint8_t port, uint8_t pin, TIM_TypeDef **outTim, uint32_t *outCh, uint32_t *outAf) {
    if (port == 0 && pin == 0) { /* D0 / PA0 -> TIM2_CH1 (AF1) */
        *outTim = TIM2;
        *outCh = 1;
        *outAf = LL_GPIO_AF_1;
        return true;
    }
    if (port == 0 && pin == 3) { /* D3 / PA3 -> TIM2_CH4 (AF1) */
        *outTim = TIM2;
        *outCh = 4;
        *outAf = LL_GPIO_AF_1;
        return true;
    }
    if (port == 0 && pin == 8) { /* IMU_HEATER_PWM / PA8 -> TIM1_CH1 (AF1) */
        *outTim = TIM1;
        *outCh = 1;
        *outAf = LL_GPIO_AF_1;
        return true;
    }
    return false;
}

STM32C5Pin::STM32C5Pin(int id, PinNumber name, PinCapability capability)
    : Pin(id, name, capability),
      port((uint8_t)(((uint32_t)name >> 4) & 0x0F)),
      pin((uint8_t)((uint32_t)name & 0x0F)),
      pwmPeriodUs(20000),
      pwmDuty(0),
      pwmActive(false) {
    enablePortClock();
}

GPIO_TypeDef *STM32C5Pin::gpioPort() const {
    switch (port) {
        case 0: return GPIOA;
        case 1: return GPIOB;
        case 2: return GPIOC;
        case 3: return GPIOD;
        case 4: return GPIOE;
        default: return GPIOA;
    }
}

void STM32C5Pin::enablePortClock() const {
    switch (port) {
        case 0: LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA); break;
        case 1: LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB); break;
        case 2: LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC); break;
        case 3: LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOD); break;
        case 4: LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOE); break;
        default: break;
    }
}

void STM32C5Pin::configureInput(PullMode pull) {
    GPIO_TypeDef *g = gpioPort();
    uint32_t p = llPin();
    LL_GPIO_SetPinMode(g, p, LL_GPIO_MODE_INPUT);
    if (pull == PullMode::Up) {
        LL_GPIO_SetPinPull(g, p, LL_GPIO_PULL_UP);
    } else if (pull == PullMode::Down) {
        LL_GPIO_SetPinPull(g, p, LL_GPIO_PULL_DOWN);
    } else {
        LL_GPIO_SetPinPull(g, p, LL_GPIO_PULL_NO);
    }
    pwmActive = false;
}

void STM32C5Pin::configureOutput() {
    GPIO_TypeDef *g = gpioPort();
    uint32_t p = llPin();
    LL_GPIO_SetPinMode(g, p, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(g, p, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(g, p, LL_GPIO_SPEED_FREQ_HIGH);
    pwmActive = false;
}

int STM32C5Pin::setDigitalValue(int value) {
    configureOutput();
    GPIO_TypeDef *g = gpioPort();
    uint32_t p = llPin();
    if (value) {
        LL_GPIO_SetOutputPin(g, p);
    } else {
        LL_GPIO_ResetOutputPin(g, p);
    }
    return DEVICE_OK;
}

int STM32C5Pin::getDigitalValue() {
    configureInput(pullMode);
    return LL_GPIO_IsInputPinSet(gpioPort(), llPin()) ? 1 : 0;
}

int STM32C5Pin::getDigitalValue(PullMode pull) {
    pullMode = pull;
    configureInput(pull);
    return LL_GPIO_IsInputPinSet(gpioPort(), llPin()) ? 1 : 0;
}

int STM32C5Pin::setAnalogValue(int value) {
    if (value < 0) value = 0;
    if (value > 1023) value = 1023;
    pwmDuty = (uint16_t)value;

    TIM_TypeDef *tim = nullptr;
    uint32_t ch = 0;
    uint32_t af = 0;
    if (!pinSupportsTimPwm(port, pin, &tim, &ch, &af)) {
        return setDigitalValue(value >= 512 ? 1 : 0);
    }

    if (tim == TIM2) {
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    } else if (tim == TIM1) {
        LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM1);
    }

    GPIO_TypeDef *g = gpioPort();
    uint32_t p = llPin();
    LL_GPIO_SetPinMode(g, p, LL_GPIO_MODE_ALTERNATE);
    if (pin < 8) {
        LL_GPIO_SetAFPin_0_7(g, p, af);
    } else {
        LL_GPIO_SetAFPin_8_15(g, p, af);
    }
    LL_GPIO_SetPinSpeed(g, p, LL_GPIO_SPEED_FREQ_HIGH);

    extern uint32_t SystemCoreClock;
    uint32_t psc = (SystemCoreClock / 1000000UL);
    if (psc > 0) psc -= 1;
    uint32_t arr = (pwmPeriodUs > 1) ? (pwmPeriodUs - 1) : 1;
    uint32_t ccr = ((uint64_t)value * (arr + 1)) / 1023ULL;

    tim->PSC = psc;
    tim->ARR = arr;

    if (ch == 1) {
        tim->CCMR1 = (tim->CCMR1 & ~(TIM_CCMR1_OC1M | TIM_CCMR1_CC1S)) |
                     (6UL << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
        tim->CCR1 = ccr;
        tim->CCER |= TIM_CCER_CC1E;
    } else if (ch == 4) {
        tim->CCMR2 = (tim->CCMR2 & ~(TIM_CCMR2_OC4M | TIM_CCMR2_CC4S)) |
                     (6UL << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
        tim->CCR4 = ccr;
        tim->CCER |= TIM_CCER_CC4E;
    }

    if (tim == TIM1) {
        tim->BDTR |= TIM_BDTR_MOE;
    }

    tim->CR1 |= TIM_CR1_ARPE;
    tim->EGR = TIM_EGR_UG;
    tim->CR1 |= TIM_CR1_CEN;
    pwmActive = true;
    return DEVICE_OK;
}

int STM32C5Pin::getAnalogValue() {
    int ch = pinToAdcChannel(port, pin);
    if (ch < 0) {
        return getDigitalValue() ? 1023 : 0;
    }

    ensureAdc1Initialized();
    LL_GPIO_SetPinMode(gpioPort(), llPin(), LL_GPIO_MODE_ANALOG);
    LL_GPIO_SetPinPull(gpioPort(), llPin(), LL_GPIO_PULL_NO);
    pwmActive = false;

    /* Configure single conversion of requested channel */
    ADC1->SQR1 = ((uint32_t)ch << ADC_SQR1_SQ1_Pos);
    ADC1->ISR = ADC_ISR_EOC | ADC_ISR_EOS;
    ADC1->CR |= ADC_CR_ADSTART;
    while (!(ADC1->ISR & ADC_ISR_EOC)) {
    }
    uint32_t raw12 = ADC1->DR & 0x0FFFU;
    /* Scale 12-bit (0..4095) down to MakeCode 10-bit (0..1023) */
    return (int)(raw12 >> 2);
}

int STM32C5Pin::setAnalogPeriod(int period) {
    if (period <= 0) return DEVICE_INVALID_PARAMETER;
    pwmPeriodUs = (uint32_t)period * 1000UL;
    return DEVICE_OK;
}

int STM32C5Pin::setAnalogPeriodUs(uint32_t period) {
    if (period == 0) return DEVICE_INVALID_PARAMETER;
    pwmPeriodUs = period;
    return DEVICE_OK;
}

uint32_t STM32C5Pin::getAnalogPeriodUs() {
    return pwmPeriodUs;
}

int STM32C5Pin::setServoValue(int value, int range, int center) {
    if (value < 0) value = 0;
    if (value > 180) value = 180;
    int half = range / 2;
    uint32_t pulse = (uint32_t)(center - half + (value * range) / 180);
    return setServoPulseUs(pulse);
}

int STM32C5Pin::setServoPulseUs(uint32_t pulseWidth) {
    pwmPeriodUs = 20000;
    if (pulseWidth > pwmPeriodUs) pulseWidth = pwmPeriodUs;
    int duty = (int)((pulseWidth * 1023ULL) / pwmPeriodUs);
    return setAnalogValue(duty);
}

int STM32C5Pin::setPull(PullMode pull) {
    pullMode = pull;
    configureInput(pull);
    return DEVICE_OK;
}

int STM32C5Pin::isTouched() {
    return 0;
}

int STM32C5Pin::eventOn(int) {
    return DEVICE_NOT_SUPPORTED;
}

} // namespace codal
