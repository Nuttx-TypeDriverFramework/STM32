/* Silent early-console stubs when UART support is disabled */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <arch/chip/stm32h7_uart_early.h>

void stm32h7_early_uart_init(void)
{
}

void stm32h7_early_uart_release(uintptr_t reg_base)
{
  (void)reg_base;
}

void stm32h7_early_uart_notify_driver_active(uintptr_t reg_base, bool active)
{
  (void)reg_base;
  (void)active;
}

void stm32h7_early_uart_release_bus_clock(uint8_t bus_group,
                                          uint32_t ll_bus_periph)
{
  (void)bus_group;
  (void)ll_bus_periph;
}

void arm_lowputc(char ch)
{
  (void)ch;
}

void up_putc(int ch)
{
  (void)ch;
}

void arm_serialinit(void)
{
}
