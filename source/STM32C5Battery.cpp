#include "STM32C5Battery.h"
#include "STM32C5Pin.h"
#include "CodalDevice.h"
#include "platform_includes.h"

namespace codal {

STM32C5Battery::STM32C5Battery(uint32_t vrefMv) : vrefMv(vrefMv) {}

uint32_t STM32C5Battery::readVoltageMv() {
    STM32C5Pin batEn(100 + 0x0F, 0x0F, PIN_CAPABILITY_DIGITAL);   /* PA15 */
    STM32C5Pin batRead(100 + 0x04, 0x04, PIN_CAPABILITY_AD);      /* PA4  */

    /* Enable battery voltage divider load switch and allow settling */
    batEn.setDigitalValue(1);
    target_wait(5);

    /* Discard first conversion after idle period */
    (void)batRead.getAnalogValue();

    /* Average 16 samples (getAnalogValue returns 10-bit 0..1023) */
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += (uint32_t)batRead.getAnalogValue();
    }

    /* Disable divider switch immediately to avoid quiescent drain */
    batEn.setDigitalValue(0);

    uint32_t avg10 = sum / 16U;
    uint32_t adcMv = (avg10 * vrefMv) / 1023U;
    /* 1:1 divider (2 x 10kOhm) halves VBAT */
    return adcMv * 2U;
}

uint8_t STM32C5Battery::readPercent() {
    uint32_t mv = readVoltageMv();
    if (mv <= 3300U) return 0;
    if (mv >= 4200U) return 100;
    return (uint8_t)(((mv - 3300U) * 100U) / 900U);
}

} // namespace codal
