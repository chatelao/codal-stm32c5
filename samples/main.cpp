#include "STM32C5.h"
#include "XiaoSTM32C5.h"

int main() {
    stm32c5_clock_init();
    stm32c5_debug_uart_init(115200);
    stm32c5_debug_uart_puts("XIAO STM32C5 CODAL boot\r\n");

    /* Active-low green user LED on PB12 (0x1C) */
    codal::STM32C5Pin led(100 + 0x1C, 0x1C, codal::PIN_CAPABILITY_DIGITAL);

    int state = 0;
    while (1) {
        led.setDigitalValue(state ? 0 : 1);
        state = !state;
        target_wait(500);
    }
    return 0;
}
