#ifndef STM32H7xx_HAL_CONF_H
#define STM32H7xx_HAL_CONF_H

#include <stdint.h>
#include <generated/typed/stm32h7_config.h>

#define HAL_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED

#ifndef DT_STM32H7_HSE_HZ
#  define DT_STM32H7_HSE_HZ UINT32_C(25000000)
#endif

#define HSE_VALUE                     DT_STM32H7_HSE_HZ
#define HSE_STARTUP_TIMEOUT           100UL
#define HSI_VALUE                     UINT32_C(64000000)
#define CSI_VALUE                     UINT32_C(4000000)
#define LSE_VALUE                     UINT32_C(32768)
#define LSE_STARTUP_TIMEOUT           5000UL
#define LSI_VALUE                     UINT32_C(32000)
#define EXTERNAL_CLOCK_VALUE          UINT32_C(12288000)
#define VDD_VALUE                     UINT32_C(3300)
#define TICK_INT_PRIORITY             0x0FUL
#define USE_RTOS                      0
#define USE_FLASH_ECC                 0U
#define USE_HAL_UART_REGISTER_CALLBACKS 0U

#include "stm32h7xx_hal_flash.h"
#include "stm32h7xx_hal_pwr.h"
#include "stm32h7xx_hal_rcc.h"
#include "stm32h7xx_hal_gpio.h"
#include "stm32h7xx_hal_cortex.h"
#include "stm32h7xx_hal_dma.h"
#include "stm32h7xx_hal_uart.h"

#define assert_param(expr) ((void)0U)

#endif /* STM32H7xx_HAL_CONF_H */
