/* No selected USART1 on this build. */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <arch/chip/stm32h7_uart_early.h>

#include "arm_internal.h"

void stm32h7_uart_early_initialize(void)
{
}

void stm32h7_uart_early_release(void)
{
}

void arm_lowputc(char ch)
{
  (void)ch;
}

void up_putc(int ch)
{
  (void)ch;
}
