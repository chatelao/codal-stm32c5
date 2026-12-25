#ifndef STM32C5_PIN_H
#define STM32C5_PIN_H

#include "Pin.h"

namespace codal {

class STM32C5Pin : public Pin {
    uint8_t port;
    uint8_t pin;
    uint32_t pwmPeriodUs;
    uint16_t pwmDuty;
    bool pwmActive;

    GPIO_TypeDef *gpioPort() const;
    uint32_t llPin() const { return (1UL << pin); }
    void enablePortClock() const;
    void configureInput(PullMode pull);
    void configureOutput();

  public:
    STM32C5Pin(int id, PinNumber name, PinCapability capability);

    virtual int setDigitalValue(int value) override;
    virtual int getDigitalValue() override;
    virtual int getDigitalValue(PullMode pull) override;
    virtual int setAnalogValue(int value) override;
    virtual int getAnalogValue() override;
    virtual int setAnalogPeriod(int period) override;
    virtual int setAnalogPeriodUs(uint32_t period) override;
    virtual uint32_t getAnalogPeriodUs() override;
    virtual int setServoValue(int value, int range = DEVICE_PIN_DEFAULT_SERVO_RANGE, int center = DEVICE_PIN_DEFAULT_SERVO_CENTER) override;
    virtual int setServoPulseUs(uint32_t pulseWidth) override;
    virtual int setPull(PullMode pull) override;
    virtual int isTouched() override;
    virtual int eventOn(int eventType) override;
};

} // namespace codal

#endif /* STM32C5_PIN_H */
