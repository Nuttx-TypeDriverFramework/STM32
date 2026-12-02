/* Chip-wide shared STM32H7 HAL/LL DMA1/DMA2 + DMAMUX1 provider */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/types.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/provider.h>
#include <arch/chip/stm32h7_dma.h>
#include <arch/chip/stm32h7_irq.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_bus.h>
#include <stm32h7xx_ll_dma.h>

#define DMA_RESULT(c)       ((os_result){ (c), OS_DOMAIN_PLATFORM, 0u, 0u })
#define STM32H7_DMA_STREAMS 16u

typedef struct stm32h7_dma_channel
{
  const stm32h7_dma_route_hw_config *hw;
  DMA_HandleTypeDef                  hal;
  os_irq_listener                    irq_listener;
  stm32h7_dma_listener              *listener;
  uint32_t                           configured_len;
  bool                               circular;
  bool                               reserved;
  bool                               active;
} stm32h7_dma_channel;

struct stm32h7_dma_provider_state
{
  spinlock_t          lock;
  stm32h7_dma_channel channels[STM32H7_DMA_STREAMS];
};

static struct stm32h7_dma_provider_state g_dma_state =
{
  .lock = SP_UNLOCKED
};

static uint32_t controller_ahb1_periph(const DMA_TypeDef *ctrl)
{
  if (ctrl == DMA1)
    {
      return LL_AHB1_GRP1_PERIPH_DMA1;
    }
  if (ctrl == DMA2)
    {
      return LL_AHB1_GRP1_PERIPH_DMA2;
    }
  return 0u;
}

static bool controller_has_reserved_locked(const DMA_TypeDef *ctrl)
{
  uint32_t i;
  for (i = 0u; i < STM32H7_DMA_STREAMS; i++)
    {
      if (g_dma_state.channels[i].reserved &&
          g_dma_state.channels[i].hw != NULL &&
          g_dma_state.channels[i].hw->controller == ctrl)
        {
          return true;
        }
    }
  return false;
}

static void clear_all_stream_flags(DMA_HandleTypeDef *hdma)
{
  __HAL_DMA_CLEAR_FLAG(hdma,
                       __HAL_DMA_GET_TC_FLAG_INDEX(hdma) |
                       __HAL_DMA_GET_HT_FLAG_INDEX(hdma) |
                       __HAL_DMA_GET_TE_FLAG_INDEX(hdma) |
                       __HAL_DMA_GET_DME_FLAG_INDEX(hdma) |
                       __HAL_DMA_GET_FE_FLAG_INDEX(hdma));
}

static void disable_all_stream_irqs(DMA_HandleTypeDef *hdma)
{
  __HAL_DMA_DISABLE_IT(hdma, DMA_IT_TC | DMA_IT_HT | DMA_IT_TE | DMA_IT_DME);
  __HAL_DMA_DISABLE_IT(hdma, DMA_IT_FE);
}

static void on_dma_stream_irq(os_irq_listener *irq_self)
{
  stm32h7_dma_channel *ch =
      OS_CONTAINER_OF(irq_self, stm32h7_dma_channel, irq_listener);
  DMA_HandleTypeDef *hdma = &ch->hal;
  stm32h7_dma_listener *listener = NULL;
  uint32_t events = 0u;
  uint32_t ht_flag;
  uint32_t tc_flag;
  uint32_t err_flags;
  irqstate_t flags;

  flags = spin_lock_irqsave(&g_dma_state.lock);
  if (!ch->reserved || ch->hw == NULL || hdma->Instance == NULL)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return;
    }

  ht_flag = __HAL_DMA_GET_HT_FLAG_INDEX(hdma);
  tc_flag = __HAL_DMA_GET_TC_FLAG_INDEX(hdma);
  err_flags = __HAL_DMA_GET_TE_FLAG_INDEX(hdma) |
              __HAL_DMA_GET_DME_FLAG_INDEX(hdma);

  if (__HAL_DMA_GET_FLAG(hdma, ht_flag) != 0u)
    {
      __HAL_DMA_CLEAR_FLAG(hdma, ht_flag);
      if (ch->circular)
        {
          events |= STM32H7_DMA_EV_HT;
        }
    }

  if (__HAL_DMA_GET_FLAG(hdma, tc_flag) != 0u)
    {
      __HAL_DMA_CLEAR_FLAG(hdma, tc_flag);
      events |= STM32H7_DMA_EV_TC;
      if (!ch->circular)
        {
          disable_all_stream_irqs(hdma);
          ch->active = false;
        }
    }

  if (__HAL_DMA_GET_FLAG(hdma, err_flags) != 0u)
    {
      __HAL_DMA_CLEAR_FLAG(hdma, err_flags);
      events |= STM32H7_DMA_EV_ERROR;
      if (!ch->circular)
        {
          disable_all_stream_irqs(hdma);
          LL_DMA_DisableStream(ch->hw->controller, ch->hw->stream_number);
          ch->active = false;
        }
    }

  if (__HAL_DMA_GET_FLAG(hdma, __HAL_DMA_GET_FE_FLAG_INDEX(hdma)) != 0u)
    {
      __HAL_DMA_CLEAR_FLAG(hdma, __HAL_DMA_GET_FE_FLAG_INDEX(hdma));
    }

  if (events != 0u)
    {
      listener = ch->listener;
    }

  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  if (listener != NULL && listener->on_dma_event != NULL)
    {
      listener->on_dma_event(listener, events);
    }
}

static stm32h7_dma_channel *resolve_token_channel(const os_dma_token *token)
{
  if (token == NULL ||
      token->provider != &stm32h7_dma.base ||
      token->slot >= STM32H7_DMA_STREAMS)
    {
      return NULL;
    }

  return &g_dma_state.channels[token->slot];
}

static os_result dma_reserve(const stm32h7_dma_route_hw_config *hw,
                             os_dma_token *out_token)
{
  struct stm32h7_irq_config irq_cfg;
  stm32h7_dma_channel *slot = NULL;
  uint32_t slot_idx = 0u;
  uint32_t ahb1_periph;
  os_result rc;
  irqstate_t flags;
  uint32_t i;

  if (out_token != NULL)
    {
      out_token->provider = NULL;
      out_token->slot = 0u;
    }

  if (hw == NULL || out_token == NULL ||
      hw->controller == NULL || hw->stream == NULL ||
      hw->stream_number >= 8u)
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  ahb1_periph = controller_ahb1_periph(hw->controller);
  if (ahb1_periph == 0u)
    {
      return DMA_RESULT(OS_CONFIG_CONFLICT);
    }

  if (hw->irq_priority < 8u || hw->irq_priority >= (1u << __NVIC_PRIO_BITS))
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1, ahb1_periph,
                                     true, false);

  flags = spin_lock_irqsave(&g_dma_state.lock);
  for (i = 0u; i < STM32H7_DMA_STREAMS; i++)
    {
      stm32h7_dma_channel *ch = &g_dma_state.channels[i];
      if (ch->reserved)
        {
          if (ch->hw != NULL && ch->hw->stream == hw->stream)
            {
              if (!controller_has_reserved_locked(hw->controller))
                {
                  (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                                     ahb1_periph, false, false);
                }
              spin_unlock_irqrestore(&g_dma_state.lock, flags);
              return DMA_RESULT(OS_BUSY);
            }
        }
      else if (slot == NULL)
        {
          slot = ch;
          slot_idx = i;
        }
    }

  if (slot == NULL)
    {
      if (!controller_has_reserved_locked(hw->controller))
        {
          (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                             ahb1_periph, false, false);
        }
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_NO_MEMORY);
    }

  if (LL_DMA_IsEnabledStream(hw->controller, hw->stream_number) != 0u)
    {
      if (!controller_has_reserved_locked(hw->controller))
        {
          (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                             ahb1_periph, false, false);
        }
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_BUSY);
    }

  memset(slot, 0, sizeof(*slot));
  slot->hw = hw;
  slot->irq_listener.on_irq = on_dma_stream_irq;
  slot->hal.Instance = hw->stream;
  slot->hal.Init.Request = hw->request;
  slot->hal.Init.Direction = DMA_PERIPH_TO_MEMORY;
  slot->hal.Init.PeriphInc = DMA_PINC_DISABLE;
  slot->hal.Init.MemInc = DMA_MINC_ENABLE;
  slot->hal.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  slot->hal.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  slot->hal.Init.Mode = DMA_NORMAL;
  slot->hal.Init.Priority = hw->priority;
  slot->hal.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
  slot->reserved = true;
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  if (HAL_DMA_Init(&slot->hal) != HAL_OK)
    {
      flags = spin_lock_irqsave(&g_dma_state.lock);
      memset(slot, 0, sizeof(*slot));
      if (!controller_has_reserved_locked(hw->controller))
        {
          (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                             ahb1_periph, false, false);
        }
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_IO_ERROR);
    }

  disable_all_stream_irqs(&slot->hal);
  clear_all_stream_flags(&slot->hal);

  /* §6.2: Attach and enable DMA stream interrupt through IRQ Provider */
  irq_cfg.irqn = hw->irqn;
  irq_cfg.priority = hw->irq_priority;
  rc = stm32h7_irq.attach(&stm32h7_irq, (const uint8_t *)&irq_cfg,
                          &slot->irq_listener);
  if (rc.code != OS_OK)
    {
      (void)HAL_DMA_DeInit(&slot->hal);
      flags = spin_lock_irqsave(&g_dma_state.lock);
      memset(slot, 0, sizeof(*slot));
      if (!controller_has_reserved_locked(hw->controller))
        {
          (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                             ahb1_periph, false, false);
        }
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return rc;
    }

  rc = stm32h7_irq.enable(&stm32h7_irq, (const uint8_t *)&irq_cfg);
  if (rc.code != OS_OK)
    {
      stm32h7_irq_detach(hw->irqn);
      (void)HAL_DMA_DeInit(&slot->hal);
      flags = spin_lock_irqsave(&g_dma_state.lock);
      memset(slot, 0, sizeof(*slot));
      if (!controller_has_reserved_locked(hw->controller))
        {
          (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                             ahb1_periph, false, false);
        }
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return rc;
    }

  out_token->provider = &stm32h7_dma.base;
  out_token->slot = slot_idx;
  return OS_RESULT_OK;
}

static os_result dma_release(const os_dma_token *token)
{
  stm32h7_dma_channel *ch = resolve_token_channel(token);
  const stm32h7_dma_route_hw_config *hw;
  uint32_t ahb1_periph;
  bool gate_off = false;
  irqstate_t flags;

  if (ch == NULL)
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  (void)stm32h7_dma_stop_sync(token, 0u);

  flags = spin_lock_irqsave(&g_dma_state.lock);
  if (!ch->reserved || ch->hw == NULL)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_INVALID_CONTEXT);
    }

  hw = ch->hw;
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  stm32h7_irq_detach(hw->irqn);
  if (ch->hal.Instance != NULL)
    {
      (void)HAL_DMA_DeInit(&ch->hal);
    }

  ahb1_periph = controller_ahb1_periph(hw->controller);
  flags = spin_lock_irqsave(&g_dma_state.lock);
  memset(ch, 0, sizeof(*ch));
  /* H8: Gate off DMA controller clock when last channel on it is released */
  if (ahb1_periph != 0u && !controller_has_reserved_locked(hw->controller))
    {
      gate_off = true;
    }
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  if (gate_off)
    {
      (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB1_GRP1,
                                         ahb1_periph, false, false);
    }

  return OS_RESULT_OK;
}

OS_DMA_PROVIDER(stm32h7_dma, struct stm32h7_dma_route_hw_config,
                dma_reserve, dma_release);

os_result stm32h7_dma_start_circular_rx(const os_dma_token *token,
                                        uintptr_t periph_addr,
                                        uintptr_t mem_bus_addr,
                                        uint32_t length,
                                        stm32h7_dma_listener *listener)
{
  stm32h7_dma_channel *ch = resolve_token_channel(token);
  const stm32h7_dma_route_hw_config *hw;
  irqstate_t flags;

  if (ch == NULL || length == 0u || length > UINT16_MAX)
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  hw = ch->hw;
  if (!ch->reserved || hw == NULL || ch->active ||
      LL_DMA_IsEnabledStream(hw->controller, hw->stream_number) != 0u)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_BUSY);
    }

  disable_all_stream_irqs(&ch->hal);
  clear_all_stream_flags(&ch->hal);
  LL_DMA_SetDataTransferDirection(hw->controller, hw->stream_number,
                                  LL_DMA_DIRECTION_PERIPH_TO_MEMORY);
  LL_DMA_SetMode(hw->controller, hw->stream_number, LL_DMA_MODE_CIRCULAR);
  LL_DMA_SetMemoryIncMode(hw->controller, hw->stream_number,
                          LL_DMA_MEMORY_INCREMENT);
  LL_DMA_ConfigAddresses(hw->controller, hw->stream_number,
                         (uint32_t)periph_addr, (uint32_t)mem_bus_addr,
                         LL_DMA_DIRECTION_PERIPH_TO_MEMORY);
  LL_DMA_SetDataLength(hw->controller, hw->stream_number, length);

  ch->listener = listener;
  ch->configured_len = length;
  ch->circular = true;
  ch->active = true;

  __HAL_DMA_ENABLE_IT(&ch->hal, DMA_IT_HT | DMA_IT_TC | DMA_IT_TE | DMA_IT_DME);
  LL_DMA_EnableStream(hw->controller, hw->stream_number);
  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_dma_start_oneshot(const os_dma_token *token,
                                    bool mem_to_periph,
                                    bool mem_inc,
                                    uintptr_t periph_addr,
                                    uintptr_t mem_bus_addr,
                                    uint32_t length,
                                    stm32h7_dma_listener *listener)
{
  stm32h7_dma_channel *ch = resolve_token_channel(token);
  const stm32h7_dma_route_hw_config *hw;
  uint32_t dir;
  uint32_t src_addr;
  uint32_t dst_addr;
  irqstate_t flags;

  if (ch == NULL || length == 0u || length > UINT16_MAX)
    {
      return DMA_RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  hw = ch->hw;
  if (!ch->reserved || hw == NULL || ch->active ||
      LL_DMA_IsEnabledStream(hw->controller, hw->stream_number) != 0u)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return DMA_RESULT(OS_BUSY);
    }

  dir = mem_to_periph ? LL_DMA_DIRECTION_MEMORY_TO_PERIPH :
                        LL_DMA_DIRECTION_PERIPH_TO_MEMORY;
  src_addr = mem_to_periph ? (uint32_t)mem_bus_addr : (uint32_t)periph_addr;
  dst_addr = mem_to_periph ? (uint32_t)periph_addr : (uint32_t)mem_bus_addr;

  disable_all_stream_irqs(&ch->hal);
  clear_all_stream_flags(&ch->hal);
  LL_DMA_SetDataTransferDirection(hw->controller, hw->stream_number, dir);
  LL_DMA_SetMode(hw->controller, hw->stream_number, LL_DMA_MODE_NORMAL);
  LL_DMA_SetMemoryIncMode(hw->controller, hw->stream_number,
                          mem_inc ? LL_DMA_MEMORY_INCREMENT :
                                    LL_DMA_MEMORY_NOINCREMENT);
  LL_DMA_ConfigAddresses(hw->controller, hw->stream_number,
                         src_addr, dst_addr, dir);
  LL_DMA_SetDataLength(hw->controller, hw->stream_number, length);

  ch->listener = listener;
  ch->configured_len = length;
  ch->circular = false;
  ch->active = true;

  __HAL_DMA_ENABLE_IT(&ch->hal, DMA_IT_TC | DMA_IT_TE | DMA_IT_DME);
  LL_DMA_EnableStream(hw->controller, hw->stream_number);
  spin_unlock_irqrestore(&g_dma_state.lock, flags);
  return OS_RESULT_OK;
}

uint32_t stm32h7_dma_stop_sync(const os_dma_token *token, uint32_t total_length)
{
  stm32h7_dma_channel *ch = resolve_token_channel(token);
  const stm32h7_dma_route_hw_config *hw;
  uint32_t budget = 100000u;
  uint32_t rem;
  irqstate_t flags;

  if (ch == NULL)
    {
      return 0u;
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  hw = ch->hw;
  if (!ch->reserved || hw == NULL)
    {
      spin_unlock_irqrestore(&g_dma_state.lock, flags);
      return 0u;
    }

  disable_all_stream_irqs(&ch->hal);
  LL_DMA_DisableStream(hw->controller, hw->stream_number);
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  while (LL_DMA_IsEnabledStream(hw->controller, hw->stream_number) != 0u &&
         budget > 0u)
    {
      budget--;
    }

  flags = spin_lock_irqsave(&g_dma_state.lock);
  rem = LL_DMA_GetDataLength(hw->controller, hw->stream_number);
  clear_all_stream_flags(&ch->hal);
  ch->active = false;
  ch->listener = NULL;
  spin_unlock_irqrestore(&g_dma_state.lock, flags);

  if (total_length == 0u || rem > total_length)
    {
      return 0u;
    }

  return total_length - rem;
}

uint32_t stm32h7_dma_get_ndtr(const os_dma_token *token)
{
  stm32h7_dma_channel *ch = resolve_token_channel(token);
  if (ch == NULL || !ch->reserved || ch->hw == NULL)
    {
      return 0u;
    }

  return LL_DMA_GetDataLength(ch->hw->controller, ch->hw->stream_number);
}
