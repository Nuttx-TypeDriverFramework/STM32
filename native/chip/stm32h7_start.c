#include <arch/armv7-m/chip_start.h>
#include <arch/chip/stm32h7_clock.h>
#include <arch/chip/stm32h7_uart_early.h>

uint32_t armv7m_chip_initialize(void)
{
  uint32_t core_hz = stm32h7_clock_initialize();
  stm32h7_uart_early_initialize();
  return core_hz;
}
