/* Chip-wide shared STM32H7 HAL-First GPIO & Pinmux provider */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/provider.h>
#include <arch/chip/stm32h7_gpio.h>
#ifdef CONFIG_OS_UART
#  include <arch/chip/stm32h7_uart_early.h>
#endif
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_bus.h>
#include <stm32h7xx_ll_gpio.h>

/* Lock C <-> C# Stm32H7Providers.cs GPIO mode/pull/speed numeric parity */
_Static_assert(GPIO_MODE_INPUT     == 0UL,  "GPIO_MODE_INPUT mismatch");
_Static_assert(GPIO_MODE_OUTPUT_PP == 1UL,  "GPIO_MODE_OUTPUT_PP mismatch");
_Static_assert(GPIO_MODE_AF_PP     == 2UL,  "GPIO_MODE_AF_PP mismatch");
_Static_assert(GPIO_MODE_OUTPUT_OD == 17UL, "GPIO_MODE_OUTPUT_OD mismatch");
_Static_assert(GPIO_MODE_AF_OD     == 18UL, "GPIO_MODE_AF_OD mismatch");

#define GPIO_RESULT(c)         ((os_result){ (c), OS_DOMAIN_GPIO, 0u, 0u })
#define STM32H7_MAX_GPIO_PORTS 11u

struct stm32h7_gpio_state
{
  spinlock_t lock;
  uint16_t   device_claimed_mask[STM32H7_MAX_GPIO_PORTS];
  uint16_t   early_console_mask[STM32H7_MAX_GPIO_PORTS];
};

static struct stm32h7_gpio_state g_gpio_state =
{
  .lock = SP_UNLOCKED
};

typedef struct stm32h7_gpio_port_desc
{
  GPIO_TypeDef *port;
  uint32_t ahb4_periph;
} stm32h7_gpio_port_desc;

static const stm32h7_gpio_port_desc k_gpio_ports[STM32H7_MAX_GPIO_PORTS] =
{
  { GPIOA, LL_AHB4_GRP1_PERIPH_GPIOA },
  { GPIOB, LL_AHB4_GRP1_PERIPH_GPIOB },
  { GPIOC, LL_AHB4_GRP1_PERIPH_GPIOC },
  { GPIOD, LL_AHB4_GRP1_PERIPH_GPIOD },
  { GPIOE, LL_AHB4_GRP1_PERIPH_GPIOE },
  { GPIOF, LL_AHB4_GRP1_PERIPH_GPIOF },
  { GPIOG, LL_AHB4_GRP1_PERIPH_GPIOG },
  { GPIOH, LL_AHB4_GRP1_PERIPH_GPIOH },
#if defined(GPIOI) && defined(LL_AHB4_GRP1_PERIPH_GPIOI)
  { GPIOI, LL_AHB4_GRP1_PERIPH_GPIOI },
#else
  { NULL, 0u },
#endif
  { GPIOJ, LL_AHB4_GRP1_PERIPH_GPIOJ },
  { GPIOK, LL_AHB4_GRP1_PERIPH_GPIOK }
};

GPIO_TypeDef *stm32h7_gpio_port_by_index(uint32_t port_index)
{
  if (port_index >= STM32H7_MAX_GPIO_PORTS)
    {
      return NULL;
    }

  return k_gpio_ports[port_index].port;
}

static bool hw_entry_valid(const stm32h7_pin_hw_entry *entry)
{
  if (entry == NULL || entry->port_index >= STM32H7_MAX_GPIO_PORTS)
    {
      return false;
    }

  return entry->port != NULL &&
         entry->port == k_gpio_ports[entry->port_index].port &&
         k_gpio_ports[entry->port_index].ahb4_periph != 0u &&
         entry->pin_mask != 0u &&
         (entry->pin_mask & (entry->pin_mask - 1u)) == 0u &&
         entry->pin_mask <= GPIO_PIN_15;
}

static void apply_hal_pin(const stm32h7_pin_hw_entry *entry)
{
  GPIO_InitTypeDef init = { 0 };
  uint32_t ahb4_periph = k_gpio_ports[entry->port_index].ahb4_periph;

  (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB4_GRP1, ahb4_periph,
                                     true, false);

  /* Configure SYSCFG PMCR analog switch on dual-pad PA0/PA1/PC2/PC3 pins:
   * *_CLOSE connects the *_C analog pad to the GPIO cell; *_OPEN isolates it.
   */
  if (entry->port_index == 0u &&
      (entry->pin_mask == GPIO_PIN_0 || entry->pin_mask == GPIO_PIN_1))
    {
      (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_APB4_GRP1,
                                         LL_APB4_GRP1_PERIPH_SYSCFG,
                                         true, false);
      if (entry->pin_mask == GPIO_PIN_0)
        {
          HAL_SYSCFG_AnalogSwitchConfig(
              SYSCFG_SWITCH_PA0,
              entry->analog_switch ? SYSCFG_SWITCH_PA0_CLOSE :
                                     SYSCFG_SWITCH_PA0_OPEN);
        }
      else
        {
          HAL_SYSCFG_AnalogSwitchConfig(
              SYSCFG_SWITCH_PA1,
              entry->analog_switch ? SYSCFG_SWITCH_PA1_CLOSE :
                                     SYSCFG_SWITCH_PA1_OPEN);
        }
    }
  else if (entry->port_index == 2u &&
           (entry->pin_mask == GPIO_PIN_2 || entry->pin_mask == GPIO_PIN_3))
    {
      (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_APB4_GRP1,
                                         LL_APB4_GRP1_PERIPH_SYSCFG,
                                         true, false);
      if (entry->pin_mask == GPIO_PIN_2)
        {
          HAL_SYSCFG_AnalogSwitchConfig(
              SYSCFG_SWITCH_PC2,
              entry->analog_switch ? SYSCFG_SWITCH_PC2_CLOSE :
                                     SYSCFG_SWITCH_PC2_OPEN);
        }
      else
        {
          HAL_SYSCFG_AnalogSwitchConfig(
              SYSCFG_SWITCH_PC3,
              entry->analog_switch ? SYSCFG_SWITCH_PC3_CLOSE :
                                     SYSCFG_SWITCH_PC3_OPEN);
        }
    }

  if (entry->mode == GPIO_MODE_OUTPUT_PP || entry->mode == GPIO_MODE_OUTPUT_OD)
    {
      /* Pre-drive output latch (HIGH when pull-up, e.g. active-low SPI CS)
       * before switching MODER so external slaves never observe a glitch.
       */
      HAL_GPIO_WritePin(entry->port, (uint16_t)entry->pin_mask,
                        entry->pull == GPIO_PULLUP ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

  init.Pin       = entry->pin_mask;
  init.Mode      = entry->mode;
  init.Pull      = entry->pull;
  init.Speed     = entry->speed;
  init.Alternate = entry->alternate;
  HAL_GPIO_Init(entry->port, &init);
}

os_result stm32h7_gpio_claim_early_pin(const stm32h7_pin_hw_entry *entry)
{
  irqstate_t flags;
  uint16_t bit;

  if (!hw_entry_valid(entry))
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  bit = (uint16_t)entry->pin_mask;
  flags = spin_lock_irqsave(&g_gpio_state.lock);
  if ((g_gpio_state.device_claimed_mask[entry->port_index] & bit) != 0u)
    {
      spin_unlock_irqrestore(&g_gpio_state.lock, flags);
      return GPIO_RESULT(OS_CONFIG_CONFLICT);
    }

  g_gpio_state.early_console_mask[entry->port_index] |= bit;
  apply_hal_pin(entry);
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return OS_RESULT_OK;
}

void stm32h7_gpio_release_early_pin(uint32_t port_index, uint32_t pin_mask)
{
  GPIO_TypeDef *port;
  uint16_t bit;
  irqstate_t flags;

  if (port_index >= STM32H7_MAX_GPIO_PORTS || pin_mask == 0u ||
      pin_mask > GPIO_PIN_15)
    {
      return;
    }

  port = k_gpio_ports[port_index].port;
  bit = (uint16_t)pin_mask;
  flags = spin_lock_irqsave(&g_gpio_state.lock);
  if ((g_gpio_state.early_console_mask[port_index] & bit) != 0u)
    {
      g_gpio_state.early_console_mask[port_index] &= (uint16_t)~bit;
      if ((g_gpio_state.device_claimed_mask[port_index] & bit) == 0u &&
          port != NULL)
        {
          HAL_GPIO_DeInit(port, pin_mask);
        }
    }

  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
}

void stm32h7_gpio_write_pin(const stm32h7_pin_hw_entry *entry, bool high)
{
  if (entry != NULL && entry->port != NULL)
    {
      HAL_GPIO_WritePin(entry->port, (uint16_t)entry->pin_mask,
                        high ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

os_result stm32h7_gpio_write_claimed_pin(uint32_t port_index,
                                         uint32_t line,
                                         bool high)
{
  GPIO_TypeDef *port;
  uint16_t bit;
  irqstate_t flags;
  bool claimed;

  if (port_index >= STM32H7_MAX_GPIO_PORTS || line > 15u)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  port = k_gpio_ports[port_index].port;
  if (port == NULL)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  bit = (uint16_t)(1u << line);
  flags = spin_lock_irqsave(&g_gpio_state.lock);
  claimed = ((g_gpio_state.device_claimed_mask[port_index] |
              g_gpio_state.early_console_mask[port_index]) & bit) != 0u;
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);

  if (!claimed)
    {
      return GPIO_RESULT(OS_CONFIG_CONFLICT);
    }

  HAL_GPIO_WritePin(port, bit, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
  return OS_RESULT_OK;
}

os_result stm32h7_gpio_read_claimed_pin(uint32_t port_index,
                                        uint32_t line,
                                        bool *out_high)
{
  GPIO_TypeDef *port;
  uint16_t bit;
  irqstate_t flags;
  bool claimed;

  if (out_high == NULL || port_index >= STM32H7_MAX_GPIO_PORTS || line > 15u)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  port = k_gpio_ports[port_index].port;
  if (port == NULL)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  bit = (uint16_t)(1u << line);
  flags = spin_lock_irqsave(&g_gpio_state.lock);
  claimed = ((g_gpio_state.device_claimed_mask[port_index] |
              g_gpio_state.early_console_mask[port_index]) & bit) != 0u;
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);

  if (!claimed)
    {
      return GPIO_RESULT(OS_CONFIG_CONFLICT);
    }

  *out_high = (HAL_GPIO_ReadPin(port, bit) == GPIO_PIN_SET);
  return OS_RESULT_OK;
}

os_result stm32h7_gpio_set_claimed_pin_open_drain(uint32_t port_index,
                                                  uint32_t line,
                                                  bool open_drain)
{
  GPIO_TypeDef *port;
  uint16_t bit;
  irqstate_t flags;

  if (port_index >= STM32H7_MAX_GPIO_PORTS || line > 15u)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  port = k_gpio_ports[port_index].port;
  if (port == NULL)
    {
      return GPIO_RESULT(OS_INVALID_ARGUMENT);
    }

  bit = (uint16_t)(1u << line);
  flags = spin_lock_irqsave(&g_gpio_state.lock);
  if ((g_gpio_state.device_claimed_mask[port_index] & bit) == 0u)
    {
      spin_unlock_irqrestore(&g_gpio_state.lock, flags);
      return GPIO_RESULT(OS_CONFIG_CONFLICT);
    }

  LL_GPIO_SetPinOutputType(port, (uint32_t)bit,
                           open_drain ? LL_GPIO_OUTPUT_OPENDRAIN :
                                        LL_GPIO_OUTPUT_PUSHPULL);
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return OS_RESULT_OK;
}

static os_result gpio_apply(const struct stm32h7_gpio_config *hw)
{
  bool reclaim_early = false;
  uint32_t rec_port = 0u;
  uint32_t rec_mask = 0u;
  uint32_t rec_mode = 0u;
  uint32_t rec_af = 0u;
  uint16_t batch_mask[STM32H7_MAX_GPIO_PORTS] = { 0 };
  irqstate_t flags;
  uint32_t i;

  if (hw == NULL || hw->entries == NULL || hw->entry_count == 0u)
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

      bit = (uint16_t)e->pin_mask;
      if (((g_gpio_state.device_claimed_mask[e->port_index] |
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
      uint16_t bit = (uint16_t)e->pin_mask;

      if ((g_gpio_state.early_console_mask[e->port_index] & bit) != 0u)
        {
          reclaim_early = true;
          rec_port = e->port_index;
          rec_mask = e->pin_mask;
          rec_mode = e->mode;
          rec_af   = e->alternate;
        }
      g_gpio_state.device_claimed_mask[e->port_index] |= bit;
    }
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);

#ifdef CONFIG_OS_UART
  if (reclaim_early)
    {
      stm32h7_early_uart_release_pin(rec_port, rec_mask, rec_mode, rec_af);
    }
#else
  (void)reclaim_early;
  (void)rec_port;
  (void)rec_mask;
  (void)rec_mode;
  (void)rec_af;
#endif

  flags = spin_lock_irqsave(&g_gpio_state.lock);
  for (i = 0u; i < hw->entry_count; i++)
    {
      apply_hal_pin(&hw->entries[i]);
    }
  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return OS_RESULT_OK;
}

static os_result gpio_release(const struct stm32h7_gpio_config *hw)
{
  irqstate_t flags;
  uint32_t i;

  if (hw == NULL || hw->entries == NULL || hw->entry_count == 0u)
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

      g_gpio_state.device_claimed_mask[e->port_index] &= (uint16_t)~e->pin_mask;
      if ((g_gpio_state.early_console_mask[e->port_index] & e->pin_mask) == 0u)
        {
          HAL_GPIO_DeInit(e->port, e->pin_mask);
        }
    }

  spin_unlock_irqrestore(&g_gpio_state.lock, flags);
  return OS_RESULT_OK;
}

OS_PIN_PROVIDER(stm32h7_gpio, struct stm32h7_gpio_config,
                gpio_apply, gpio_release);
