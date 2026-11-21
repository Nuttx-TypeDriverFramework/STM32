#ifndef __STM32H7_UART_TYPED_H
#define __STM32H7_UART_TYPED_H

#include <nuttx/typed/platform.h>
#include <nuttx/typed/types.h>
#include <stdbool.h>

/* One selected H723 USART1 hardware owner.  The Board's IRQ provider binds
 * this ISR before the UART backend is published. */
int stm32h7_uart_typed_isr(int irq, void *context, void *arg);
bool stm32h7_uart_typed_irq_idle(void);
os_result stm32h7_uart_typed_backend_register(
    os_descriptor_id descriptor, const os_platform_snapshot *snapshot);
os_result stm32h7_uart_typed_dma_register_routes(
    const os_platform_snapshot *snapshot);

#endif
