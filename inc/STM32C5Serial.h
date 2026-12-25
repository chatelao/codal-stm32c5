#ifndef STM32C5_SERIAL_H
#define STM32C5_SERIAL_H

#include "Pin.h"
#include "Serial.h"
#include "platform_includes.h"

namespace codal {

/**
 * Hardware USART1 serial driver for XIAO STM32C5 (PA9=TX AF7, PA10=RX AF7).
 * Inherits codal::Serial so MakeCode's libs/serial works natively.
 */
class STM32C5Serial : public Serial {
    USART_TypeDef *usart;
    uint32_t baud;

  protected:
    virtual int enableInterrupt(SerialInterruptType t) override;
    virtual int disableInterrupt(SerialInterruptType t) override;
    virtual int configurePins(Pin &tx, Pin &rx) override;

  public:
    STM32C5Serial(Pin &tx, Pin &rx, USART_TypeDef *device = USART1);
    virtual ~STM32C5Serial();

    virtual int putc(char c) override;
    virtual int getc() override;
    virtual int setBaudrate(uint32_t baudrate) override;

    void handleIRQ();
};

} // namespace codal

#endif /* STM32C5_SERIAL_H */
