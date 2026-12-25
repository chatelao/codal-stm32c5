#include "platform_includes.h"
#include "XiaoSTM32C5.h"

extern "C" void xiao_stm32c5_board_init(void) {
    /*
     * Safe XIAO STM32C5 board-specific defaults applied immediately at boot:
     *   - PB14 (D15 / CAN_STB): HIGH -> TCAN3403-Q1 transceiver in standby
     *   - PA8  (IMU_HEATER_PWM): LOW -> IMU heating resistors OFF
     *   - PA15 (BAT_EN):         LOW -> battery divider load switch OFF
     */
    LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_14);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_14, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOB, LL_GPIO_PIN_14, LL_GPIO_OUTPUT_PUSHPULL);

    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_8);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_8, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOA, LL_GPIO_PIN_8, LL_GPIO_OUTPUT_PUSHPULL);

    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_15);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_15, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOA, LL_GPIO_PIN_15, LL_GPIO_OUTPUT_PUSHPULL);
}
