#ifndef STM32C5_I2C_H
#define STM32C5_I2C_H

#include "I2C.h"
#include "STM32C5Pin.h"

namespace codal {

class STM32C5I2C : public I2C {
    Pin &sda;
    Pin &scl;
    uint32_t freqHz;

    void delayHalf();
    void startCond();
    void stopCond();
    bool writeByte(uint8_t b);
    uint8_t readByte(bool ack);

  public:
    using I2C::read;
    using I2C::write;

    STM32C5I2C(Pin &sda, Pin &scl);
    virtual int setFrequency(uint32_t frequency) override;
    virtual int write(uint16_t address, uint8_t *data, int len, bool repeated = false) override;
    virtual int read(uint16_t address, uint8_t *data, int len, bool repeated = false) override;
};

} // namespace codal

#endif /* STM32C5_I2C_H */
