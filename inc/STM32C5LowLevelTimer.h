#ifndef STM32C5_LOW_LEVEL_TIMER_H
#define STM32C5_LOW_LEVEL_TIMER_H

#include "LowLevelTimer.h"

namespace codal {

/**
 * 32-bit hardware timer backed by TIM5 (kept separate from TIM2 used for D0/D3 PWM).
 */
class STM32C5LowLevelTimer : public LowLevelTimer {
    uint32_t clockSpeedKHz;

  public:
    STM32C5LowLevelTimer();

    virtual int enable() override;
    virtual int enableIRQ() override;
    virtual int disable() override;
    virtual int disableIRQ() override;
    virtual int reset() override;
    virtual int setMode(TimerMode t) override;
    virtual int setCompare(uint8_t channel, uint32_t value) override;
    virtual int offsetCompare(uint8_t channel, uint32_t value) override;
    virtual int clearCompare(uint8_t channel) override;
    virtual uint32_t captureCounter() override;
    virtual int setClockSpeed(uint32_t speedKHz) override;
    virtual int setBitMode(TimerBitMode t) override;
    virtual int setIRQPriority(int priority) override;
};

} // namespace codal

#endif /* STM32C5_LOW_LEVEL_TIMER_H */
