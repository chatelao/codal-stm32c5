#ifndef STM32C5_BATTERY_H
#define STM32C5_BATTERY_H

#include <stdint.h>

namespace codal {

/**
 * XIAO STM32C5 battery voltage monitor.
 *   BAT_EN   = PA15 (active-high TPS22916CNYFPR load switch)
 *   BAT_READ = PA4  (ADC1_IN4, 10k/10k divider -> VBAT = ADC_mV * 2)
 */
class STM32C5Battery {
    uint32_t vrefMv;

  public:
    explicit STM32C5Battery(uint32_t vrefMv = 3300);

    /** Enable divider, wait 5ms, discard first conversion, average 16 samples, disable divider. */
    uint32_t readVoltageMv();

    /** Linear LiPo approximation (3300 mV = 0%, 4200 mV = 100%). */
    uint8_t readPercent();
};

} // namespace codal

#endif /* STM32C5_BATTERY_H */
