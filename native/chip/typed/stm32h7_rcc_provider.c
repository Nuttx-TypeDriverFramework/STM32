/* Chip-wide shared STM32H7 HAL-First RCC peripheral & core clock provider */
#include <nuttx/config.h>
#include <nuttx/typed/provider.h>
#include <arch/chip/stm32h7_rcc.h>
#ifdef CONFIG_OS_UART
#  include <arch/chip/stm32h7_uart_early.h>
#endif
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>

#define RCC_RESULT(c) ((os_result){ (c), OS_DOMAIN_PLATFORM, 0u, 0u })

static os_result rcc_enable(const struct stm32h7_rcc_config *hw)
{
  if (hw == NULL)
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  if (!stm32h7_ll_bus_clock_control((uint8_t)hw->bus_group, hw->ll_bus_periph,
                                    true, false))
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  return OS_RESULT_OK;
}

static os_result rcc_disable(const struct stm32h7_rcc_config *hw)
{
  if (hw == NULL)
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

#ifdef CONFIG_OS_UART
  /* Retire early polling console cleanly BEFORE gating off its APB bus clock */
  stm32h7_early_uart_release_bus_clock((uint8_t)hw->bus_group, hw->ll_bus_periph);
#endif

  if (!stm32h7_ll_bus_clock_control((uint8_t)hw->bus_group, hw->ll_bus_periph,
                                    false, false))
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  return OS_RESULT_OK;
}

static os_result rcc_get_rate_hz(const struct stm32h7_rcc_config *hw,
                                 uint64_t *out_hz)
{
  uint32_t hz;

  if (out_hz == NULL)
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  if (hw == NULL)
    {
      hz = stm32h7_variant_core_clock_hz();
    }
  else if (hw->hal_periph_clk != 0u)
    {
      hz = stm32h7_periph_clock_hz(hw->hal_periph_clk);
    }
  else
    {
      hz = HAL_RCC_GetHCLKFreq();
    }

  if (hz == 0u)
    {
      return RCC_RESULT(OS_UNAVAILABLE);
    }

  *out_hz = (uint64_t)hz;
  return OS_RESULT_OK;
}

OS_CLOCK_PROVIDER(stm32h7_rcc, struct stm32h7_rcc_config,
                  rcc_enable, rcc_disable, rcc_get_rate_hz);
