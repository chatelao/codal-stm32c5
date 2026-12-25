#include "STM32C5Serial.h"
#include "ErrorNo.h"

extern uint32_t SystemCoreClock;

namespace codal {

static STM32C5Serial *s_usart1Instance = nullptr;

STM32C5Serial::STM32C5Serial(Pin &tx, Pin &rx, USART_TypeDef *device)
    : Serial(tx, rx), usart(device ? device : USART1), baud(115200) {
    if (usart == USART1) {
        s_usart1Instance = this;
        LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1);
    }
    configurePins(tx, rx);
    setBaudrate(baud);
    NVIC_SetPriority(USART1_IRQn, 2);
    NVIC_EnableIRQ(USART1_IRQn);
}

STM32C5Serial::~STM32C5Serial() {
    if (s_usart1Instance == this) {
        s_usart1Instance = nullptr;
    }
}

int STM32C5Serial::configurePins(Pin &tx, Pin &rx) {
    (void)tx;
    (void)rx;
    /* XIAO STM32C5 D6=PA9 (USART1_TX, AF7), D7=PA10 (USART1_RX, AF7) */
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_9, LL_GPIO_AF_7);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_9, LL_GPIO_SPEED_FREQ_HIGH);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_10, LL_GPIO_AF_7);
    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_10, LL_GPIO_PULL_UP);
    return DEVICE_OK;
}

int STM32C5Serial::setBaudrate(uint32_t baudrate) {
    if (baudrate == 0)
        return DEVICE_INVALID_PARAMETER;
    baud = baudrate;
    uint32_t cr1 = usart->CR1;
    usart->CR1 = cr1 & ~USART_CR1_UE;
    usart->BRR = (::SystemCoreClock + (baud / 2U)) / baud;
    usart->CR1 = (cr1 & (USART_CR1_RXNEIE | USART_CR1_TXEIE)) | USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
    return DEVICE_OK;
}

int STM32C5Serial::enableInterrupt(SerialInterruptType t) {
    if (t == RxInterrupt) {
        usart->CR1 |= USART_CR1_RXNEIE;
    } else if (t == TxInterrupt) {
        target_disable_irq();
        usart->CR1 |= USART_CR1_TXEIE;
        while ((usart->CR1 & USART_CR1_TXEIE) && (usart->ISR & USART_ISR_TXE)) {
            dataTransmitted();
        }
        target_enable_irq();
    }
    return DEVICE_OK;
}

int STM32C5Serial::disableInterrupt(SerialInterruptType t) {
    if (t == RxInterrupt) {
        usart->CR1 &= ~USART_CR1_RXNEIE;
    } else if (t == TxInterrupt) {
        usart->CR1 &= ~USART_CR1_TXEIE;
    }
    return DEVICE_OK;
}

int STM32C5Serial::putc(char c) {
    while ((usart->ISR & USART_ISR_TXE) == 0U) {
    }
    usart->TDR = (uint8_t)c;
    return DEVICE_OK;
}

int STM32C5Serial::getc() {
    if ((usart->ISR & USART_ISR_RXNE) == 0U)
        return DEVICE_NO_DATA;
    return (int)(usart->RDR & 0xFFU);
}

void STM32C5Serial::handleIRQ() {
    uint32_t isr = usart->ISR;
    /* Clear framing/noise/overrun errors to prevent RX lockup */
    if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) {
        usart->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    }
    if ((isr & USART_ISR_RXNE) && (usart->CR1 & USART_CR1_RXNEIE)) {
        dataReceived((char)(usart->RDR & 0xFFU));
    }
    if ((isr & USART_ISR_TXE) && (usart->CR1 & USART_CR1_TXEIE)) {
        dataTransmitted();
    }
}

} // namespace codal

extern "C" void USART1_IRQHandler(void) {
    if (codal::s_usart1Instance) {
        codal::s_usart1Instance->handleIRQ();
    }
}
