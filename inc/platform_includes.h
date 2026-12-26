#ifndef PLATFORM_INCLUDES_H
#define PLATFORM_INCLUDES_H

#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef STM32C5A3xx
#define STM32C5A3xx 1
#endif

#include "stm32c5xx.h"
#include "stm32c5xx_ll_bus.h"
#include "stm32c5xx_ll_flash.h"
#include "stm32c5xx_ll_icache.h"
#include "stm32c5xx_ll_rcc.h"
#include "stm32c5xx_ll_gpio.h"
#include "stm32c5xx_ll_tim.h"
#include "stm32c5xx_ll_usart.h"
#include "stm32c5xx_ll_adc.h"
#include "stm32c5xx_ll_comp.h"
#include "stm32c5xx_ll_dac.h"
#include "stm32c5xx_ll_i2c.h"
#include "stm32c5xx_ll_spi.h"

#include "CodalConfig.h"

#endif /* PLATFORM_INCLUDES_H */
