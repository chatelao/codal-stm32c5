#ifndef STM32C5_H
#define STM32C5_H

#include "CodalConfig.h"
#include "CodalDevice.h"
#include "Timer.h"
#include "STM32C5LowLevelTimer.h"
#include "STM32C5Pin.h"
#include "STM32C5I2C.h"
#include "STM32C5SPI.h"
#include "STM32C5Serial.h"
#include "STM32C5Battery.h"
#include "STM32C5HeatedIMU.h"
#include "STM32C5FDCAN.h"
#include "STM32C5Analog.h"

extern "C" {
void stm32c5_clock_init(void);
void stm32c5_debug_uart_init(uint32_t baud);
void stm32c5_debug_uart_putc(char c);
void stm32c5_debug_uart_puts(const char *s);
}

#endif /* STM32C5_H */
