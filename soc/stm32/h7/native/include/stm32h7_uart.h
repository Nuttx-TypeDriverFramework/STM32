#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_H

#include <arch/chip/stm32h7_variant.h>
#include <nuttx/typed/driver.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_HAL_DRIVER

struct stm32h7_uart_driver_config
{
  USART_TypeDef *instance;
  bool enable_fifo;
};

typedef struct stm32h7_uart_priv_storage
{
  _Alignas(8) uint8_t opaque[240];
} stm32h7_uart_priv_storage;

OS_DRIVER_DECLARE(stm32h7_uart_driver, struct stm32h7_uart_driver_config);

#endif /* USE_HAL_DRIVER */

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_H */
