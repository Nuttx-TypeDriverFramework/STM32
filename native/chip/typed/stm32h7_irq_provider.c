/* Chip-wide shared STM32H7 HAL-First Cortex-M7 NVIC interrupt provider */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/init.h>
#include <nuttx/typed/provider.h>
#include <arch/chip/irq.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32h7_cmsis.h"

#define IRQ_RESULT(c)         ((os_result){ (c), OS_DOMAIN_PLATFORM, 0u, 0u })
#define STM32H7_MAX_IRQ_SLOTS 32u

struct stm32h7_irq_slot
{
  IRQn_Type      irqn;
  os_irq_handler handler;
  void          *arg;
  bool           used;
};

struct stm32h7_irq_state
{
  spinlock_t              lock;
  struct stm32h7_irq_slot slots[STM32H7_MAX_IRQ_SLOTS];
};

static struct stm32h7_irq_state g_irq_state;

static bool irq_cfg_valid(const stm32h7_irq_hw_config *hw)
{
  return hw != NULL &&
         (int32_t)hw->irqn >= 0 &&
         (uint32_t)hw->irqn < (uint32_t)DT_STM32H7_EXT_IRQ_COUNT &&
         hw->priority >= 8u &&
         hw->priority < (1u << __NVIC_PRIO_BITS);
}

static int irq_trampoline(int nuttx_irq, void *context, void *arg)
{
  const struct stm32h7_irq_slot *slot = arg;
  os_irq_handler fn;
  void *fn_arg;

  (void)nuttx_irq;
  (void)context;
  if (slot != NULL)
    {
      fn = slot->handler;
      fn_arg = slot->arg;
      if (fn != NULL)
        {
          fn(fn_arg);
        }
    }

  return 0;
}

static os_result nvic_attach(void *context, const void *config,
                             os_irq_handler handler, void *arg)
{
  const stm32h7_irq_hw_config *hw = config;
  struct stm32h7_irq_slot *slot = NULL;
  irqstate_t flags;
  uint32_t i;

  if (context != &g_irq_state || !irq_cfg_valid(hw) || handler == NULL)
    {
      return IRQ_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_irq_state.lock);
  for (i = 0u; i < STM32H7_MAX_IRQ_SLOTS; i++)
    {
      if (g_irq_state.slots[i].used && g_irq_state.slots[i].irqn == hw->irqn)
        {
          slot = &g_irq_state.slots[i];
          break;
        }

      if (!g_irq_state.slots[i].used && slot == NULL)
        {
          slot = &g_irq_state.slots[i];
        }
    }

  if (slot == NULL)
    {
      spin_unlock_irqrestore(&g_irq_state.lock, flags);
      return IRQ_RESULT(OS_NO_MEMORY);
    }

  struct stm32h7_irq_slot prev_slot = *slot;
  slot->irqn = hw->irqn;
  slot->handler = handler;
  slot->arg = arg;
  slot->used = true;

  HAL_NVIC_SetPriority(hw->irqn, hw->priority, 0u);
  if (irq_attach(ARMV7M_IRQ_NUMBER((uint32_t)hw->irqn), irq_trampoline,
                 slot) < 0)
    {
      *slot = prev_slot;
      spin_unlock_irqrestore(&g_irq_state.lock, flags);
      return IRQ_RESULT(OS_IO_ERROR);
    }

  spin_unlock_irqrestore(&g_irq_state.lock, flags);
  return IRQ_RESULT(OS_OK);
}

static os_result nvic_enable(void *context, const void *config)
{
  const stm32h7_irq_hw_config *hw = config;

  if (context != &g_irq_state || !irq_cfg_valid(hw))
    {
      return IRQ_RESULT(OS_INVALID_ARGUMENT);
    }

  HAL_NVIC_SetPriority(hw->irqn, hw->priority, 0u);
  HAL_NVIC_EnableIRQ(hw->irqn);
  return IRQ_RESULT(OS_OK);
}

static os_result nvic_disable(void *context, const void *config)
{
  const stm32h7_irq_hw_config *hw = config;

  if (context != &g_irq_state || !irq_cfg_valid(hw))
    {
      return IRQ_RESULT(OS_INVALID_ARGUMENT);
    }

  HAL_NVIC_DisableIRQ(hw->irqn);
  return IRQ_RESULT(OS_OK);
}

static const os_irq_provider_ops g_irq_ops =
{
  .enable = nvic_enable,
  .disable = nvic_disable,
  .attach = nvic_attach
};

static os_result stm32h7_irq_sys_init(const struct os_platform_boot_desc *boot)
{
  irqstate_t flags;

  (void)boot;
  flags = spin_lock_irqsave(&g_irq_state.lock);
  memset(g_irq_state.slots, 0, sizeof(g_irq_state.slots));
  spin_unlock_irqrestore(&g_irq_state.lock, flags);
  return os_irq_provider_register(STM32H7_PROVIDER_DEV_IRQ, &g_irq_ops,
                                  &g_irq_state);
}
OS_SYS_INIT(stm32h7_irq_provider, stm32h7_irq_sys_init,
            OS_INIT_LEVEL_SOC_INFRA, 15);
