#ifndef STM32C5_ANALOG_H
#define STM32C5_ANALOG_H

#include "CodalConfig.h"
#include "ErrorNo.h"
#include "platform_includes.h"

namespace codal {

#ifndef CODAL_ANALOG_FRONTEND_IFACE_DEFINED
#define CODAL_ANALOG_FRONTEND_IFACE_DEFINED

class AnalogOpAmp {
  public:
    virtual int start(int channel, int mode) = 0;
    virtual int setTopology(int channel, int topology) {
        (void)channel;
        (void)topology;
        return DEVICE_NOT_SUPPORTED;
    }
    virtual int stop(int channel) = 0;
    virtual bool isRunning(int channel) = 0;
};

class AnalogComparator {
  public:
    virtual int start(int channel, int refSource, int filter, bool inverted) = 0;
    virtual int setThresholdMv(int channel, int millivolts) {
        (void)channel;
        (void)millivolts;
        return DEVICE_NOT_SUPPORTED;
    }
    virtual int stop(int channel) = 0;
    virtual bool getOutput(int channel) = 0;
    virtual int enableInterrupt(int channel, int edge, void (*cb)(int channel, bool state)) = 0;
    virtual int setWindowMode(bool enabled) {
        (void)enabled;
        return DEVICE_NOT_SUPPORTED;
    }
};

#endif /* CODAL_ANALOG_FRONTEND_IFACE_DEFINED */

/**
 * Hardware COMP1 + 12-bit DAC1 comparator driver for STM32C5A3CG (XIAO STM32C5).
 *
 *   - Channel 0 -> COMP1 (0x40004000, COMP1_IRQn = 76)
 *   - IN+       -> PA0 (A0 / D0, COMP1_INP IO1)
 *   - IN-       -> PA1 (A1 / D1, ExternalPin) | VREFINT (InternalVRef) | DAC1_CH1 (InternalDAC)
 *   - STM32C5A3CG has no hardware OPAMP and a single comparator (no window mode).
 */
class STM32C5Comparator : public AnalogComparator {
    void (*irqCb)(int channel, bool state);
    int irqEdge;
    uint32_t vrefMv;

    void ensureDacEnabled();

  public:
    explicit STM32C5Comparator(uint32_t vrefMv = 3300);

    virtual int start(int channel, int refSource, int filter, bool inverted) override;
    virtual int setThresholdMv(int channel, int millivolts) override;
    virtual int stop(int channel) override;
    virtual bool getOutput(int channel) override;
    virtual int enableInterrupt(int channel, int edge, void (*cb)(int channel, bool state)) override;

    void handleIRQ();
};

extern STM32C5Comparator stm32c5Comparator;

} // namespace codal

#endif /* STM32C5_ANALOG_H */
