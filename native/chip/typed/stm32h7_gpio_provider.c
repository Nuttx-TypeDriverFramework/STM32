/* Chip-wide shared STM32H7 HAL-First GPIO & Pinmux provider */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/init.h>
#include <nuttx/typed/provider.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32h7_cmsis.h"

#define GPIO_RESULT(c)         ((os_result){ (c), OS_DOMAIN_GPIO, 0u, 0u })
#define STM32H7_MAX_GPIO_PORTS 11u

struct stm32h7_gpio_state
{
  spinlock_t lock;
  uint16_t   claimed_mask[STM32H7_MAX_GPIO_PORTS];
};

static struct stm32h7_gpio_state g_gpio_state;

static bool hw_entry_valid(const stm32h7_pin_hw_entry *entry)
{
  uint32_t pin = entry->active.Pin;
  return entry->port != NULL &&
         entry->ahb4_periph != 0u &&
         entry->port_index < STM32H7_MAX_GPIO_PORTS &&
         pin != 0u && (pin & (pin - 1u)) == 0u &&
         pin <= GPIO_PIN_15;
}

static void apply_hal_pin(GPIO_TypeDef *port, uint32_t ahb4_periph,
                          const GPIO_InitTypeDef *cfg, bool initial_set)
{
  GPIO_InitTypeDef init = *cfg;

  (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB4_GRP1, ahb4_periph,
                                     true, false);
  if (init.Mode == GPIO_MODE_OUTPUT_PP || init.Mode == GPIO_MODE_OUTPUT_OD)
    {
      HAL_GPIO_WritePin(port, (uint16_t)init.Pin,
                        initial_set ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

  HAL_GPIO_Init(port, &init);
}

static os_result gpio_apply(void *context, const void *config)
{
  const stm32h7_pin_state_hw_config *hw = config;
  uint16_t batch_mask[STM32H7_MAX_GPIO_PORTS] = { 0 };
  irqstate_t flags;
  uint32_t i;

  if (context != &g_gpio_state || hw == NULL ||
      hw->entries == NULL || hw->entry_count == 0u)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_gpio_state.lock);
  for (i = 0u; i < hw->entry_count; i++)
    {
      const stm32h7_pin_hw_entry *e = &hw->entries[i];
      uint16_t bit;

      if (!hw_entry_valid(e))
        {
          spin_unlock_irqrestore(&g_gpio_state.lock, flags);
          return GPIO_RESULT(OS_INVALID_ARGUMENT);
        }

      bit = (uint16_t)e->active.Pin;
      if (((g_gpio_state.claimed_mask[e->port_index] |
            batch_mask[e->port_index]) & bit) != 0u)
        {
          spin_unlock_irqrestore(&g_gpio_state.lock, flags);
          return GPIO_RESULT(OS_CONFIG_CONFLICT);
        }

      batch_mask[e->port_index] |= bit;
    }

  for (i = 0u; i < hw->entry_count; i++)
    {
      const stm32h7_pin_hw_entry *e = &hw->entries[i];
      g_gpio_state.claimed_mask[e->port_index] |= (uint16_t)e->active.Pin;
      apply_hal_pin(e->port, e->ahb4_periph, &e->active, e->initial_set != 0u);
    }

  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return GPIO_RESULT(OS_OK);
}

static os_result gpio_release(void *context, const void *config)
{
  const stm32h7_pin_state_hw_config *hw = config;
  irqstate_t flags;
  uint32_t i;

  if (context != &g_gpio_state || hw == NULL ||
      hw->entries == NULL || hw->entry_count == 0u)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_gpio_state.lock);
  for (i = 0u; i < hw->entry_count; i++)
    {
      const stm32h7_pin_hw_entry *e = &hw->entries[i];
      if (!hw_entry_valid(e))
        {
          continue;
        }

      if (e->has_sleep != 0u)
        {
          apply_hal_pin(e->port, e->ahb4_periph, &e->sleep, false);
        }
      else
        {
          HAL_GPIO_DeInit(e->port, e->active.Pin);
        }

      g_gpio_state.claimed_mask[e->port_index] &= (uint16_t)~e->active.Pin;
    }

  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return GPIO_RESULT(OS_OK);
}

static const os_pin_provider_ops g_gpio_ops =
{
  .apply = gpio_apply,
  .release = gpio_release
};

static os_result stm32h7_gpio_sys_init(const struct os_platform_boot_desc *boot)
{
  irqstate_t flags;

  (void)boot;
  flags = spin_lock_irqsave(&g_gpio_state.lock);
  memset(g_gpio_state.claimed_mask, 0, sizeof(g_gpio_state.claimed_mask));
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return os_pin_provider_register(STM32H7_PROVIDER_DEV_GPIO, &g_gpio_ops,
                                  &g_gpio_state);
}
OS_SYS_INIT(stm32h7_gpio_provider, stm32h7_gpio_sys_init,
            OS_INIT_LEVEL_SOC_INFRA, 10);
