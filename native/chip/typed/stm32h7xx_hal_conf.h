#ifndef STM32H7xx_HAL_CONF_H
#define STM32H7xx_HAL_CONF_H

#include <stdint.h>
#include <arch/chip/stm32h723_clock.h>

#define HAL_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED

#define HSE_VALUE g_stm32h723_clock_plan.hse_hz
#define HSE_STARTUP_TIMEOUT 100UL
#define HSI_VALUE UINT32_C(64000000)
#define CSI_VALUE UINT32_C(4000000)
#define LSE_VALUE UINT32_C(32768)
#define LSE_STARTUP_TIMEOUT 5000UL
#define LSI_VALUE UINT32_C(32000)
#define EXTERNAL_CLOCK_VALUE UINT32_C(12288000)
#define VDD_VALUE UINT32_C(3300)
#define USE_RTOS 0
#define USE_HAL_UART_REGISTER_CALLBACKS 0U

#include "stm32h7xx_hal_flash.h"
#include "stm32h7xx_hal_rcc.h"
#include "stm32h7xx_hal_gpio.h"
#include "stm32h7xx_hal_cortex.h"
#include "stm32h7xx_hal_dma.h"
#include "stm32h7xx_hal_uart.h"

#define assert_param(expr) ((void)0U)

#endif
