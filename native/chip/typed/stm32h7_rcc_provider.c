/* Chip-wide shared STM32H7 HAL-First RCC peripheral & core clock provider */
#include <nuttx/config.h>
#include <nuttx/typed/init.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/provider.h>
#ifdef CONFIG_OS_UART
#  include <arch/chip/stm32h7_uart_early.h>
#endif
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>

#define RCC_RESULT(c) ((os_result){ (c), OS_DOMAIN_PLATFORM, 0u, 0u })

static const os_clock_provider_ops g_rcc_ops;

static os_result rcc_enable(void *context, const void *config)
{
  const stm32h7_clock_hw_config *hw = config;

  if (context != &g_rcc_ops || hw == NULL)
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  /* Chip-wide shared kernel clock muxes (e.g. USART16910 / USART234578) are
   * locked once during boot in stm32h7_variant_clock_init(); runtime session
   * open only gates the peripheral's dedicated APB/AHB bus clock.
   */
  if (!stm32h7_ll_bus_clock_control(hw->bus_group, hw->ll_bus_periph, true,
                                    false))
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  return RCC_RESULT(OS_OK);
}

static os_result rcc_disable(void *context, const void *config)
{
  const stm32h7_clock_hw_config *hw = config;

  if (context != &g_rcc_ops || hw == NULL)
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

#ifdef CONFIG_OS_UART
  /* Retire early polling console cleanly BEFORE gating off its APB bus clock */
  stm32h7_early_uart_release_bus_clock(hw->bus_group, hw->ll_bus_periph);
#endif

  if (!stm32h7_ll_bus_clock_control(hw->bus_group, hw->ll_bus_periph, false,
                                    false))
    {
      return RCC_RESULT(OS_INVALID_ARGUMENT);
    }

  return RCC_RESULT(OS_OK);
}

static os_result rcc_get_rate_hz(void *context, const void *config,
                                 uint32_t *out_hz)
{
  const stm32h7_clock_hw_config *hw = config;
  uint32_t hz;

  if (context != &g_rcc_ops || out_hz == NULL)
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

  *out_hz = hz;
  return RCC_RESULT(OS_OK);
}

static const os_clock_provider_ops g_rcc_ops =
{
  .enable = rcc_enable,
  .disable = rcc_disable,
  .get_rate_hz = rcc_get_rate_hz
};

static os_result stm32h7_rcc_sys_init(const struct os_platform_boot_desc *boot)
{
  (void)boot;
  return os_clock_provider_register(STM32H7_PROVIDER_DEV_RCC, &g_rcc_ops,
                                    (void *)&g_rcc_ops);
}
OS_SYS_INIT(stm32h7_rcc_provider, stm32h7_rcc_sys_init,
            OS_INIT_LEVEL_SOC_INFRA, 05);
