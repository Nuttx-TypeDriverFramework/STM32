/* Silent early-console stubs when UART support is disabled */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <arch/chip/stm32h7_uart_early.h>

__attribute__((weak)) const stm32h7_early_uart_config_t
g_stm32h7_early_uart_config =
{
  .enabled = false
};

void stm32h7_early_uart_init(const stm32h7_early_uart_config_t *cfg)
{
  (void)cfg;
}

void stm32h7_early_uart_release(uintptr_t reg_base)
{
  (void)reg_base;
}

void stm32h7_early_uart_retire_unclaimed(void)
{
}

void stm32h7_early_uart_release_pin(uint32_t port_index,
                                    uint32_t pin_mask,
                                    uint32_t new_mode,
                                    uint32_t new_alternate)
{
  (void)port_index;
  (void)pin_mask;
  (void)new_mode;
  (void)new_alternate;
}

void stm32h7_early_uart_notify_driver_active(uintptr_t reg_base,
                                             uint32_t baudrate,
                                             uint8_t bus_group,
                                             uint32_t ll_bus_periph,
                                             bool is_chosen_console,
                                             bool active)
{
  (void)reg_base;
  (void)baudrate;
  (void)bus_group;
  (void)ll_bus_periph;
  (void)is_chosen_console;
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
