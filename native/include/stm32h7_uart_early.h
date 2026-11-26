#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_EARLY_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_EARLY_H

#include <stdbool.h>
#include <stdint.h>

void stm32h7_early_uart_init(void);
void stm32h7_early_uart_release(uintptr_t reg_base);
void stm32h7_early_uart_notify_driver_active(uintptr_t reg_base, bool active);
void stm32h7_early_uart_release_bus_clock(uint8_t bus_group,
                                          uint32_t ll_bus_periph);

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_EARLY_H */
