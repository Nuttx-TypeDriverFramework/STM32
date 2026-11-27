#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_EARLY_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_EARLY_H

#include <nuttx/typed/platform.h>
#include <stdbool.h>
#include <stdint.h>

#define STM32H7_EARLY_CONSOLE_MAGIC UINT32_C(0x37484E43)

void stm32h7_early_uart_init(const os_dtb_early_header *hdr);
void stm32h7_early_uart_release(uintptr_t reg_base);
void stm32h7_early_uart_notify_driver_active(uintptr_t reg_base, bool active);
void stm32h7_early_uart_release_bus_clock(uint8_t bus_group,
                                          uint32_t ll_bus_periph);

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_UART_EARLY_H */
