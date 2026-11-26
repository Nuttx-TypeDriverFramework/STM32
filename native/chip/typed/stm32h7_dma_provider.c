/* Chip-wide shared STM32H7 HAL-First DMA1/DMA2 + DMAMUX1 provider */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/init.h>
#include <arch/chip/irq.h>
#include <arch/chip/stm32h7_dma.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_dma.h"

#define DMA_RESULT(c)       ((os_result){ (c), OS_DOMAIN_PLATFORM, 0u, 0u })
#define STM32H7_DMA_STREAMS 16u

struct stm32h7_dma_channel
{
  const stm32h7_dma_route_hw_config *hw;
  DMA_HandleTypeDef                  hal;
  stm32h7_dma_event_cb               on_event;
  void                              *cb_arg;
  uint32_t                           channel_id;
  bool                               reserved;
  bool                               releasing;
  bool                               active;
  bool                               event_pending;
  bool                               event_error;
};

struct stm32h7_dma_provider_state
{
  spinlock_t          lock;
  stm32h7_dma_channel channels[STM32H7_DMA_STREAMS];
};

static struct stm32h7_dma_provider_state g_dma_state;

static bool stream_hw_enabled(const stm32h7_dma_route_hw_config *hw)
{
  /* LL used for stream EN-bit check because HAL_DMA has no non-mutating IsEnabled API */
  return LL_DMA_IsEnabledStream(hw->controller, hw->ll_stream) != 0u;
}

static void hal_dma_cplt_cb(DMA_HandleTypeDef *hdma)
{
  stm32h7_dma_channel *ch = hdma->Parent;
  if (ch != NULL)
    {
      ch->event_pending = true;
      ch->event_error = false;
    }
}

static void hal_dma_error_cb(DMA_HandleTypeDef *hdma)
{
  stm32h7_dma_channel *ch = hdma->Parent;
  if (ch != NULL)
    {
      /* For DME/FE without TE, ST HAL leaves ITs enabled and CR.EN=1; mask
       * stream ITs and trigger async abort so DMEIF cannot storm or stick BUSY.
       */
      __HAL_DMA_DISABLE_IT(hdma, DMA_IT_DME | DMA_IT_TE | DMA_IT_TC);
      __HAL_DMA_DISABLE_IT(hdma, DMA_IT_FE);
      if (HAL_DMA_GetState(hdma) == HAL_DMA_STATE_BUSY ||
          stream_hw_enabled(ch->hw))
        {
          hdma->State = HAL_DMA_STATE_BUSY;
          (void)HAL_DMA_Abort_IT(hdma);
        }

      ch->event_pending = true;
      ch->event_error = true;
    }
}

static void hal_dma_abort_cb(DMA_HandleTypeDef *hdma)
{
  stm32h7_dma_channel *ch = hdma->Parent;
  if (ch != NULL)
    {
      /* Async abort completion only marks channel inactive; never synthesize a
       * normal XferCplt event to upper-layer RX/TX callbacks.
       */
      ch->active = false;
    }
}

static int stm32h7_dma_stream_isr(int irq, void *context, void *arg)
{
  stm32h7_dma_channel *ch = arg;
  stm32h7_dma_event_cb cb = NULL;
  void *cb_arg = NULL;
  bool err = false;
  irqstate_t flags;

  (void)irq;
  (void)context;
  if (ch == NULL)
    {
      return 0;
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  ch->event_pending = false;
  ch->event_error = false;
  HAL_DMA_IRQHandler(&ch->hal);
  if (ch->event_pending && ch->active)
    {
      err = ch->event_error ||
            HAL_DMA_GetError(&ch->hal) != HAL_DMA_ERROR_NONE;
      cb = ch->on_event;
      cb_arg = ch->cb_arg;
    }

  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  if (cb != NULL)
    {
      cb(cb_arg, err);
    }

  return 0;
}

static os_result dma_reserve(void *context,
                             const struct os_dma_link_desc *link,
                             void **out_token)
{
  const stm32h7_dma_route_hw_config *hw;
  stm32h7_dma_channel *free_slot = NULL;
  irqstate_t flags;
  uint32_t i;

  if (out_token != NULL)
    {
      *out_token = NULL;
    }

  if (context != &g_dma_state || link == NULL || out_token == NULL ||
      link->channel_id >= STM32H7_DMA_STREAMS || link->hw_config == NULL)
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  hw = link->hw_config;
  if (hw->controller == NULL || hw->stream == NULL || hw->ahb1_periph == 0u)
    {
      return DMA_RESULT(OS_CONFIG_CONFLICT);
    }

  if (hw->irq_priority < 8u || hw->irq_priority >= (1u << __NVIC_PRIO_BITS))
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1, hw->ahb1_periph,
                                     true, false);

  flags = spin_lock_irqsave(&g_dma_state.lock);
  for (i = 0u; i < STM32H7_DMA_STREAMS; i++)
    {
      stm32h7_dma_channel *ch = &g_dma_state.channels[i];
      if (ch->reserved)
        {
          if (ch->hw->stream == hw->stream ||
              ch->channel_id == link->channel_id)
            {
              spin_unlock_irqrestore(&g_dma_state.lock, flags);
              return DMA_RESULT(OS_BUSY);
            }
        }
      else if (free_slot == NULL)
        {
          free_slot = ch;
        }
    }

  if (free_slot == NULL)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_NO_MEMORY);
    }

  if (stream_hw_enabled(hw))
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_BUSY);
    }

  memset(free_slot, 0, sizeof(*free_slot));
  free_slot->hw = hw;
  free_slot->hal.Instance = hw->stream;
  free_slot->hal.Init = hw->init;
  free_slot->channel_id = link->channel_id;
  free_slot->reserved = true;
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  if (HAL_DMA_Init(&free_slot->hal) != HAL_OK)
    {
      flags = spin_lock_irqsave(&g_dma_state.lock);
      memset(free_slot, 0, sizeof(*free_slot));
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_IO_ERROR);
    }

  free_slot->hal.Parent = free_slot;
  free_slot->hal.XferCpltCallback = hal_dma_cplt_cb;
  free_slot->hal.XferErrorCallback = hal_dma_error_cb;
  free_slot->hal.XferAbortCallback = hal_dma_abort_cb;

  HAL_NVIC_SetPriority(hw->irqn, hw->irq_priority, 0u);
  if (irq_attach(ARMV7M_IRQ_NUMBER((uint32_t)hw->irqn), stm32h7_dma_stream_isr,
                 free_slot) < 0)
    {
      (void)HAL_DMA_DeInit(&free_slot->hal);
      flags = spin_lock_irqsave(&g_dma_state.lock);
      memset(free_slot, 0, sizeof(*free_slot));
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_IO_ERROR);
    }

  HAL_NVIC_EnableIRQ(hw->irqn);
  *out_token = free_slot;
  return DMA_RESULT(OS_OK);
}

static os_result dma_observe_idle(void *context, void *token, bool *out_idle)
{
  stm32h7_dma_channel *ch = token;
  irqstate_t flags;

  if (context != &g_dma_state || ch == NULL || out_idle == NULL ||
      ch < &g_dma_state.channels[0] ||
      ch >= &g_dma_state.channels[STM32H7_DMA_STREAMS])
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  if (!ch->reserved || ch->releasing || ch->hw == NULL)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_INVALID_CONTEXT);
    }

  *out_idle = !ch->active && !stream_hw_enabled(ch->hw);
  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return DMA_RESULT(OS_OK);
}

static os_result dma_release(void *context, void *token)
{
  stm32h7_dma_channel *ch = token;
  const stm32h7_dma_route_hw_config *hw;
  irqstate_t flags;

  if (context != &g_dma_state || ch == NULL ||
      ch < &g_dma_state.channels[0] ||
      ch >= &g_dma_state.channels[STM32H7_DMA_STREAMS])
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  if (!ch->reserved || ch->releasing || ch->hw == NULL || ch->active ||
      stream_hw_enabled(ch->hw))
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_BUSY);
    }

  hw = ch->hw;
  ch->releasing = true;
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  HAL_NVIC_DisableIRQ(hw->irqn);
  (void)irq_detach(ARMV7M_IRQ_NUMBER((uint32_t)hw->irqn));
  if (ch->hal.Instance != NULL)
    {
      (void)HAL_DMA_DeInit(&ch->hal);
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  memset(ch, 0, sizeof(*ch));
  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return DMA_RESULT(OS_OK);
}

static const os_dma_provider_ops g_dma_ops =
{
  .reserve = dma_reserve,
  .observe_idle = dma_observe_idle,
  .release = dma_release
};

static os_result stm32h7_dma_sys_init(const struct os_platform_boot_desc *boot)
{
  irqstate_t flags;

  (void)boot;
  flags = spin_lock_irqsave(&g_dma_state.lock);
  memset(g_dma_state.channels, 0, sizeof(g_dma_state.channels));
  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return os_dma_provider_register(STM32H7_PROVIDER_DEV_DMA, &g_dma_ops,
                                  &g_dma_state);
}
OS_SYS_INIT(stm32h7_dma_provider, stm32h7_dma_sys_init,
            OS_INIT_LEVEL_SOC_INFRA, 20);

/* H7-common bus driver DMA stream helpers */

os_result stm32h7_dma_start(stm32h7_dma_channel *ch,
                            uintptr_t periph_addr,
                            uintptr_t mem_addr,
                            uint32_t length,
                            stm32h7_dma_event_cb on_event,
                            void *cb_arg)
{
  const stm32h7_dma_route_hw_config *hw;
  bool mem_to_periph;
  uintptr_t src;
  uintptr_t dst;
  irqstate_t flags;

  if (ch == NULL || ch < &g_dma_state.channels[0] ||
      ch >= &g_dma_state.channels[STM32H7_DMA_STREAMS] ||
      length == 0u || length > UINT16_MAX)
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  hw = ch->hw;
  if (!ch->reserved || ch->releasing || hw == NULL ||
      ch->active || stream_hw_enabled(hw))
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_BUSY);
    }

  ch->on_event = on_event;
  ch->cb_arg = cb_arg;
  ch->hal.ErrorCode = HAL_DMA_ERROR_NONE;
  mem_to_periph = hw->init.Direction == DMA_MEMORY_TO_PERIPH;
  src = mem_to_periph ? mem_addr : periph_addr;
  dst = mem_to_periph ? periph_addr : mem_addr;
  if (HAL_DMA_Start_IT(&ch->hal, (uint32_t)src, (uint32_t)dst, length) !=
      HAL_OK)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_IO_ERROR);
    }

  ch->active = true;
  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return DMA_RESULT(OS_OK);
}

void stm32h7_dma_abort_async(stm32h7_dma_channel *ch)
{
  irqstate_t flags;

  if (ch == NULL)
    {
      return;
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  if (ch->active && HAL_DMA_GetState(&ch->hal) == HAL_DMA_STATE_BUSY)
    {
      (void)HAL_DMA_Abort_IT(&ch->hal);
    }

  spin_unlock_irqrestore(&g_dma_state.lock, flags);
}

bool stm32h7_dma_is_settled(stm32h7_dma_channel *ch)
{
  HAL_DMA_StateTypeDef st;
  irqstate_t flags;

  if (ch == NULL || ch->hw == NULL)
    {
      return true;
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  if (stream_hw_enabled(ch->hw))
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return false;
    }

  st = HAL_DMA_GetState(&ch->hal);
  if (ch->hal.Instance != NULL && st != HAL_DMA_STATE_READY)
    {
      /* ST HAL_DMA_Abort rejects State != HAL_DMA_STATE_BUSY (e.g. ABORT=0x05
       * after HAL_DMA_Abort_IT when 0 bytes transferred and no TCIF fired, or
       * ERROR). Hardware CR.EN is already 0 here, so forcing BUSY lets
       * HAL_DMA_Abort clear ITs/IFCR/DMAMUX flags in 0 wait iterations and
       * reset State cleanly back to HAL_DMA_STATE_READY.
       */
      ch->hal.State = HAL_DMA_STATE_BUSY;
      (void)HAL_DMA_Abort(&ch->hal);
    }

  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return true;
}

uint32_t stm32h7_dma_remaining(const stm32h7_dma_channel *ch)
{
  if (ch == NULL || ch->hal.Instance == NULL)
    {
      return 0u;
    }

  return __HAL_DMA_GET_COUNTER(&ch->hal);
}

void stm32h7_dma_mark_inactive(stm32h7_dma_channel *ch)
{
  irqstate_t flags;

  if (ch != NULL)
    {
      flags = spin_lock_irqsave(&g_dma_state.lock);
      ch->active = false;
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
    }
}
