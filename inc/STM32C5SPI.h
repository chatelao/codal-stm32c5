#ifndef STM32C5_SPI_H
#define STM32C5_SPI_H

#include "SPI.h"
#include "STM32C5Pin.h"

namespace codal {

class STM32C5SPI : public SPI {
    Pin &mosi;
    Pin &miso;
    Pin &sclk;
    int bits;
    int mode;
    uint32_t freqHz;

    uint32_t transferWord(uint32_t data);

  public:
    STM32C5SPI(Pin &mosi, Pin &miso, Pin &sclk);
    virtual int setFrequency(uint32_t frequency) override;
    virtual int setMode(int mode, int bits = 8) override;
    virtual int write(int data) override;
    virtual int transfer(const uint8_t *txBuffer, uint32_t txSize, uint8_t *rxBuffer, uint32_t rxSize) override;
};

} // namespace codal

#endif /* STM32C5_SPI_H */
