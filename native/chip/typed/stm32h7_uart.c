/* STM32H7 family HAL/LL explicit split-ops (cpu/dma) Typed UART driver */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/backend/uart.h>
#include <nuttx/typed/driver.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/provider.h>
#include <nuttx/typed/types.h>
#ifdef CONFIG_OS_DMA
#  include <arch/chip/stm32h7_dma.h>
#endif
#include <arch/chip/stm32h7_irq.h>
#include <arch/chip/stm32h7_uart.h>
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_usart.h>

#define STM32H7_MAX_UART_PORTS 11u
#define STM32H7_RX_IRQ_BATCH   32u
#define UART_RES(c)            ((os_result){ (c), OS_DOMAIN_UART, 0u, 0u })

typedef struct stm32h7_uart_port
{
  os_uart_backend                          backend;
  os_irq_listener                          irq_listener;
#ifdef CONFIG_OS_DMA
  stm32h7_dma_listener                     rx_dma_listener;
  stm32h7_dma_listener                     tx_dma_listener;
  os_dma_token                             rx_dma_tok;
  os_dma_token                             tx_dma_tok;
#endif
  const os_device_desc                    *dev;
  const struct stm32h7_uart_driver_config *hw_cfg;
  os_uart_port                            *family_port;
  UART_HandleTypeDef                       hal;
  spinlock_t                               lock;
  uint32_t                                 rx_ring_bytes;
  const uint8_t                           *tx_buf;
  uint32_t                                 tx_len;
  uint32_t                                 tx_sent;
  uint32_t                                 tx_step_len;
  uint8_t                                  data_bits;
  bool                                     use_rx_dma;
  bool                                     use_tx_dma;
  bool                                     tx_is_last_chunk;
  bool                                     tx_dma_done;
  bool                                     configured;
  bool                                     rx_running;
  bool                                     tx_running;
  bool                                     in_use;
} stm32h7_uart_port;

static stm32h7_uart_port g_uart_ports[STM32H7_MAX_UART_PORTS];

static bool has_rx_errors(UART_HandleTypeDef *huart)
{
  return __HAL_UART_GET_FLAG(huart, UART_FLAG_PE) ||
         __HAL_UART_GET_FLAG(huart, UART_FLAG_FE) ||
         __HAL_UART_GET_FLAG(huart, UART_FLAG_NE) ||
         __HAL_UART_GET_FLAG(huart, UART_FLAG_ORE);
}

static void clear_rx_errors(UART_HandleTypeDef *huart)
{
  __HAL_UART_CLEAR_FLAG(huart,
                        UART_CLEAR_PEF | UART_CLEAR_FEF |
                        UART_CLEAR_NEF | UART_CLEAR_OREF);
}

static void disable_rx_irqs(UART_HandleTypeDef *huart)
{
  __HAL_UART_DISABLE_IT(huart, UART_IT_RXNE);
  __HAL_UART_DISABLE_IT(huart, UART_IT_IDLE);
  __HAL_UART_DISABLE_IT(huart, UART_IT_PE);
  __HAL_UART_DISABLE_IT(huart, UART_IT_ERR);
}

static HAL_StatusTypeDef wait_uart_te_re_ack(UART_HandleTypeDef *huart)
{
  uint32_t start = HAL_GetTick();
  bool need_te = (huart->Init.Mode & UART_MODE_TX) != 0u;
  bool need_re = (huart->Init.Mode & UART_MODE_RX) != 0u;

  while ((need_te && !LL_USART_IsActiveFlag_TEACK(huart->Instance)) ||
         (need_re && !LL_USART_IsActiveFlag_REACK(huart->Instance)))
    {
      if ((HAL_GetTick() - start) > 20u)
        {
          return HAL_TIMEOUT;
        }
    }

  return HAL_OK;
}

#ifdef CONFIG_OS_DMA
static void on_rx_dma_event(stm32h7_dma_listener *dma_self, uint32_t events)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(dma_self, stm32h7_uart_port, rx_dma_listener);
  uint32_t rx_flags = 0u;

  if ((events & STM32H7_DMA_EV_ERROR) != 0u)
    {
      rx_flags |= OS_UART_RX_ERROR;
    }

  if (port->family_port != NULL)
    {
      os_uart_backend_rx_event(port->family_port, rx_flags);
    }
}

static void on_tx_dma_event(stm32h7_dma_listener *dma_self, uint32_t events)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(dma_self, stm32h7_uart_port, tx_dma_listener);
  bool done_notify = false;
  bool err_notify = false;
  uint32_t err_sent = 0u;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->tx_running || !port->use_tx_dma)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  LL_USART_DisableDMAReq_TX(port->hal.Instance);
  port->tx_dma_done = true;

  if ((events & STM32H7_DMA_EV_ERROR) != 0u)
    {
      err_sent = stm32h7_dma_stop_sync(&port->tx_dma_tok, port->tx_step_len);
      port->tx_running = false;
      err_notify = true;
    }
  else if (!port->tx_is_last_chunk)
    {
      /* Intermediate DMA chunk: notify family runtime immediately to feed next chunk */
      port->tx_running = false;
      done_notify = true;
    }
  else if (__HAL_UART_GET_FLAG(&port->hal, UART_FLAG_TC))
    {
      __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
      port->tx_running = false;
      done_notify = true;
    }
  else
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TC);
    }

  spin_unlock_irqrestore(&port->lock, flags);

  if (port->family_port != NULL)
    {
      if (err_notify)
        {
          os_uart_backend_tx_error(port->family_port, err_sent);
        }
      else if (done_notify)
        {
          os_uart_backend_tx_done(port->family_port);
        }
    }
}
#endif /* CONFIG_OS_DMA */

static void on_uart_irq(os_irq_listener *irq_self)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(irq_self, stm32h7_uart_port, irq_listener);
  UART_HandleTypeDef *huart = &port->hal;
  bool notify_tx_done = false;
  irqstate_t flags;

  if (huart->Instance == NULL)
    {
      return;
    }

  for (;;)
    {
      uint8_t rx_batch[STM32H7_RX_IRQ_BATCH];
      uint32_t pushed = 0u;
      uint32_t rx_flags = 0u;
      bool notify_rx_dma = false;
      bool notify_rx_cpu = false;
      bool use_rx_dma_snap = false;

      flags = spin_lock_irqsave(&port->lock);

      if (port->rx_running)
        {
          use_rx_dma_snap = port->use_rx_dma;
          if (use_rx_dma_snap)
            {
              bool err = has_rx_errors(huart);
              bool idle = __HAL_UART_GET_IT_SOURCE(huart, UART_IT_IDLE) != RESET &&
                          __HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE);
              if (err)
                {
                  clear_rx_errors(huart);
                  rx_flags |= OS_UART_RX_ERROR;
                  notify_rx_dma = true;
                }
              if (idle)
                {
                  __HAL_UART_CLEAR_IDLEFLAG(huart);
                  rx_flags |= OS_UART_RX_IDLE_END;
                  notify_rx_dma = true;
                }
            }
          else
            {
              while (pushed < STM32H7_RX_IRQ_BATCH)
                {
                  bool err = has_rx_errors(huart);
                  bool has_byte = __HAL_UART_GET_FLAG(huart, UART_FLAG_RXNE) != 0u;
                  if (!err && !has_byte)
                    {
                      break;
                    }
                  if (err)
                    {
                      clear_rx_errors(huart);
                      rx_flags |= OS_UART_RX_ERROR;
                      notify_rx_cpu = true;
                    }
                  if (has_byte)
                    {
                      uint8_t b = LL_USART_ReceiveData8(huart->Instance);
                      if (port->data_bits == 7u)
                        {
                          b &= 0x7Fu;
                        }
                      rx_batch[pushed++] = b;
                      notify_rx_cpu = true;
                    }
                }

              if (__HAL_UART_GET_IT_SOURCE(huart, UART_IT_IDLE) != RESET &&
                  __HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE) &&
                  !__HAL_UART_GET_FLAG(huart, UART_FLAG_RXNE))
                {
                  __HAL_UART_CLEAR_IDLEFLAG(huart);
                  rx_flags |= OS_UART_RX_IDLE_END;
                  notify_rx_cpu = true;
                }
            }
        }

      if (port->tx_running && !port->use_tx_dma &&
          __HAL_UART_GET_IT_SOURCE(huart, UART_IT_TXE) != RESET &&
          __HAL_UART_GET_FLAG(huart, UART_FLAG_TXE))
        {
          while (port->tx_sent < port->tx_len &&
                 __HAL_UART_GET_FLAG(huart, UART_FLAG_TXE))
            {
              LL_USART_TransmitData8(huart->Instance,
                                     port->tx_buf[port->tx_sent++]);
            }

          if (port->tx_sent >= port->tx_len)
            {
              __HAL_UART_DISABLE_IT(huart, UART_IT_TXE);
              __HAL_UART_ENABLE_IT(huart, UART_IT_TC);
            }
        }

      if (port->tx_running &&
          __HAL_UART_GET_IT_SOURCE(huart, UART_IT_TC) != RESET &&
          __HAL_UART_GET_FLAG(huart, UART_FLAG_TC))
        {
          __HAL_UART_DISABLE_IT(huart, UART_IT_TC);
          __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_TCF);
          port->tx_running = false;
          notify_tx_done = true;
        }

      spin_unlock_irqrestore(&port->lock, flags);

      if (port->family_port != NULL)
        {
          if (notify_rx_dma)
            {
              os_uart_backend_rx_event(port->family_port, rx_flags);
            }
          else if (notify_rx_cpu)
            {
              os_uart_backend_rx_push(port->family_port, rx_batch,
                                      pushed, rx_flags);
            }
        }

      if (pushed < STM32H7_RX_IRQ_BATCH || use_rx_dma_snap)
        {
          break;
        }
    }

  if (notify_tx_done && port->family_port != NULL)
    {
      os_uart_backend_tx_done(port->family_port);
    }
}

static os_result uart_configure(os_uart_backend *hw,
                                const os_uart_line *line,
                                os_uart_line *actual)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  uint32_t ker_hz;
  uint32_t div;
  uint32_t real_baud;
  uint32_t err_baud;
  uint32_t word_len;
  HAL_StatusTypeDef hal_rc;
  irqstate_t flags;

  if (line == NULL || actual == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  if ((line->data_bits != 7u && line->data_bits != 8u) ||
      line->parity > OS_UART_PARITY_ODD ||
      (line->stop_half_bits != 2u &&
       line->stop_half_bits != 3u &&
       line->stop_half_bits != 4u))
    {
      return UART_RES(OS_UNSUPPORTED);
    }

  ker_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  if (ker_hz == 0u || line->baudrate == 0u ||
      UINT64_C(16) * line->baudrate > ker_hz ||
      UINT64_C(65535) * line->baudrate < ker_hz)
    {
      return UART_RES(OS_UNSUPPORTED);
    }

  div = (ker_hz + line->baudrate / 2u) / line->baudrate;
  real_baud = (ker_hz + div / 2u) / div;
  err_baud = real_baud > line->baudrate ?
             (real_baud - line->baudrate) :
             (line->baudrate - real_baud);
  if ((uint64_t)err_baud * 50u > line->baudrate)
    {
      return UART_RES(OS_UNSUPPORTED);
    }

  if (line->parity == OS_UART_PARITY_NONE)
    {
      word_len = line->data_bits == 7u ? UART_WORDLENGTH_7B :
                                         UART_WORDLENGTH_8B;
    }
  else
    {
      word_len = line->data_bits == 7u ? UART_WORDLENGTH_8B :
                                         UART_WORDLENGTH_9B;
    }

  flags = spin_lock_irqsave(&port->lock);
  if (port->tx_running || port->rx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_BUSY);
    }

  port->configured = false;
  memset(&port->hal.Init, 0, sizeof(port->hal.Init));
  memset(&port->hal.AdvancedInit, 0, sizeof(port->hal.AdvancedInit));
  port->hal.Instance            = port->hw_cfg->instance;
  port->hal.Init.BaudRate       = line->baudrate;
  port->hal.Init.WordLength     = word_len;
  port->hal.Init.StopBits       = line->stop_half_bits == 2u ? UART_STOPBITS_1 :
                                  line->stop_half_bits == 3u ? UART_STOPBITS_1_5 :
                                                               UART_STOPBITS_2;
  port->hal.Init.Parity         = line->parity == OS_UART_PARITY_NONE ?
                                  UART_PARITY_NONE :
                                  line->parity == OS_UART_PARITY_EVEN ?
                                  UART_PARITY_EVEN : UART_PARITY_ODD;
  port->hal.Init.Mode           = UART_MODE_TX_RX;
  port->hal.Init.HwFlowCtl      = UART_HWCONTROL_NONE;
  port->hal.Init.OverSampling   = UART_OVERSAMPLING_16;
  port->hal.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  port->hal.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  spin_unlock_irqrestore(&port->lock, flags);

  stm32h7_early_uart_release((uintptr_t)port->hw_cfg->instance);

  hal_rc = HAL_UART_Init(&port->hal);
  if (hal_rc == HAL_OK)
    {
      if (port->hw_cfg->enable_fifo)
        {
          hal_rc = HAL_UARTEx_SetTxFifoThreshold(&port->hal,
                                                 UART_TXFIFO_THRESHOLD_1_8);
          if (hal_rc == HAL_OK)
            {
              hal_rc = HAL_UARTEx_SetRxFifoThreshold(&port->hal,
                                                     UART_RXFIFO_THRESHOLD_1_8);
            }
          if (hal_rc == HAL_OK)
            {
              hal_rc = HAL_UARTEx_EnableFifoMode(&port->hal);
            }
        }
      else
        {
          hal_rc = HAL_UARTEx_DisableFifoMode(&port->hal);
        }

      if (hal_rc == HAL_OK)
        {
          hal_rc = wait_uart_te_re_ack(&port->hal);
        }
    }

  if (hal_rc != HAL_OK)
    {
      stm32h7_early_uart_notify_driver_active(
          (uintptr_t)port->hw_cfg->instance, false);
      return UART_RES(OS_IO_ERROR);
    }

  flags = spin_lock_irqsave(&port->lock);
  port->data_bits = line->data_bits;
  port->configured = true;
  *actual = *line;
  actual->baudrate = real_baud;
  spin_unlock_irqrestore(&port->lock, flags);

  stm32h7_early_uart_notify_driver_active((uintptr_t)port->hw_cfg->instance,
                                          true);
  return OS_RESULT_OK;
}

static os_result uart_rx_start_cpu(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  irqstate_t flags = spin_lock_irqsave(&port->lock);

  if (!port->configured || port->rx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  clear_rx_errors(&port->hal);
  __HAL_UART_CLEAR_IDLEFLAG(&port->hal);
  port->rx_ring_bytes = 0u;
  port->use_rx_dma = false;
  port->rx_running = true;

  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_RXNE);
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_IDLE);
  if (port->hal.Init.Parity != UART_PARITY_NONE)
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_PE);
    }
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_ERR);

  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

#ifdef CONFIG_OS_DMA
static os_result uart_rx_start_dma(os_uart_backend *hw,
                                   uintptr_t aligned_ring_addr,
                                   uint32_t ring_bytes)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  uintptr_t rdr;
  irqstate_t flags;
  os_result rc;

  if (aligned_ring_addr == 0u || ring_bytes == 0u || ring_bytes > UINT16_MAX)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->configured || port->rx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  if (port->hw_cfg->rx_dma == NULL)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_UNSUPPORTED);
    }

  rc = os_device_dma_token(port->dev, 0u, &port->rx_dma_tok);
  if (rc.code != OS_OK)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return rc;
    }

  clear_rx_errors(&port->hal);
  __HAL_UART_CLEAR_IDLEFLAG(&port->hal);
  rdr = LL_USART_DMA_GetRegAddr(port->hal.Instance,
                                LL_USART_DMA_REG_DATA_RECEIVE);
  rc = stm32h7_dma_start_circular_rx(&port->rx_dma_tok, rdr,
                                     aligned_ring_addr, ring_bytes,
                                     &port->rx_dma_listener);
  if (rc.code != OS_OK)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return rc;
    }

  port->rx_ring_bytes = ring_bytes;
  port->use_rx_dma = true;
  port->rx_running = true;
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_IDLE);
  if (port->hal.Init.Parity != UART_PARITY_NONE)
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_PE);
    }
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_ERR);
  LL_USART_EnableDMAReq_RX(port->hal.Instance);
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

static uint32_t uart_rx_write_index(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  uint32_t ndtr;

  if (!port->rx_running || !port->use_rx_dma || port->rx_ring_bytes == 0u)
    {
      return 0u;
    }

  ndtr = stm32h7_dma_get_ndtr(&port->rx_dma_tok);
  if (ndtr == 0u || ndtr > port->rx_ring_bytes)
    {
      return 0u;
    }

  return (port->rx_ring_bytes - ndtr) % port->rx_ring_bytes;
}
#endif /* CONFIG_OS_DMA */

static os_result uart_rx_stop(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  bool had_dma = false;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->rx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return OS_RESULT_OK;
    }

  disable_rx_irqs(&port->hal);
  LL_USART_DisableDMAReq_RX(port->hal.Instance);
  had_dma = port->use_rx_dma;
  port->rx_running = false;
  port->use_rx_dma = false;
  port->rx_ring_bytes = 0u;
  spin_unlock_irqrestore(&port->lock, flags);

#ifdef CONFIG_OS_DMA
  if (had_dma)
    {
      (void)stm32h7_dma_stop_sync(&port->rx_dma_tok, 0u);
    }
#else
  (void)had_dma;
#endif

  return OS_RESULT_OK;
}

static os_result uart_tx_cpu(os_uart_backend *hw,
                             const uint8_t *buf,
                             uint32_t len)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  irqstate_t flags;

  if (buf == NULL || len == 0u)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->configured || port->tx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  port->tx_buf = buf;
  port->tx_len = len;
  port->tx_sent = 0u;
  port->tx_step_len = len;
  port->use_tx_dma = false;
  port->tx_is_last_chunk = true;
  port->tx_dma_done = false;
  port->tx_running = true;
  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TXE);
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

#ifdef CONFIG_OS_DMA
static os_result uart_tx_dma(os_uart_backend *hw,
                             uintptr_t safe_dma_addr,
                             uint32_t len,
                             bool is_last_chunk)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  uint32_t tx_dma_idx;
  uintptr_t tdr;
  irqstate_t flags;
  os_result rc;

  if (safe_dma_addr == 0u || len == 0u || len > UINT16_MAX)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->configured || port->tx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  if (port->hw_cfg->tx_dma == NULL)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_UNSUPPORTED);
    }

  tx_dma_idx = port->hw_cfg->rx_dma != NULL ? 1u : 0u;
  rc = os_device_dma_token(port->dev, tx_dma_idx, &port->tx_dma_tok);
  if (rc.code != OS_OK)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return rc;
    }

  port->tx_buf = NULL;
  port->tx_len = len;
  port->tx_sent = 0u;
  port->tx_step_len = len;
  port->tx_is_last_chunk = is_last_chunk;
  port->tx_dma_done = false;
  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);

  tdr = LL_USART_DMA_GetRegAddr(port->hal.Instance,
                                LL_USART_DMA_REG_DATA_TRANSMIT);
  rc = stm32h7_dma_start_oneshot(&port->tx_dma_tok, true, true,
                                 tdr, safe_dma_addr, len,
                                 &port->tx_dma_listener);
  if (rc.code != OS_OK)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return rc;
    }

  port->use_tx_dma = true;
  port->tx_running = true;
  LL_USART_EnableDMAReq_TX(port->hal.Instance);
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}
#endif /* CONFIG_OS_DMA */

static uint32_t uart_tx_abort(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  uint32_t partial = 0u;
  bool was_dma = false;
  bool dma_already_done = false;
  uint32_t step_len = 0u;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->tx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return 0u;
    }

  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TXE);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TC);
  LL_USART_DisableDMAReq_TX(port->hal.Instance);
  was_dma = port->use_tx_dma;
  dma_already_done = port->tx_dma_done;
  step_len = port->tx_step_len;
  partial = port->tx_sent;
  port->tx_running = false;
  port->use_tx_dma = false;
  spin_unlock_irqrestore(&port->lock, flags);

#ifdef CONFIG_OS_DMA
  if (was_dma)
    {
      partial = dma_already_done ?
                step_len :
                stm32h7_dma_stop_sync(&port->tx_dma_tok, step_len);
    }
#else
  (void)was_dma;
  (void)dma_already_done;
  (void)step_len;
#endif

  flags = spin_lock_irqsave(&port->lock);
  __HAL_UART_SEND_REQ(&port->hal, UART_TXDATA_FLUSH_REQUEST);
  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
  spin_unlock_irqrestore(&port->lock, flags);
  return partial;
}

static os_result uart_shutdown(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  bool was_configured;
  irqstate_t flags;

  (void)uart_rx_stop(hw);
  (void)uart_tx_abort(hw);

  flags = spin_lock_irqsave(&port->lock);
  was_configured = port->configured;
  port->configured = false;
  spin_unlock_irqrestore(&port->lock, flags);

  if (port->hw_cfg != NULL && port->hw_cfg->instance != NULL)
    {
      stm32h7_early_uart_notify_driver_active(
          (uintptr_t)port->hw_cfg->instance, false);
    }

  if (was_configured && port->hal.Instance != NULL)
    {
      (void)HAL_UART_DeInit(&port->hal);
    }

  return OS_RESULT_OK;
}

static const os_uart_backend_ops g_stm32h7_uart_ops =
{
  .configure      = uart_configure,
  .tx_cpu         = uart_tx_cpu,
#ifdef CONFIG_OS_DMA
  .tx_dma         = uart_tx_dma,
#else
  .tx_dma         = NULL,
#endif
  .tx_abort       = uart_tx_abort,
  .rx_start_cpu   = uart_rx_start_cpu,
#ifdef CONFIG_OS_DMA
  .rx_start_dma   = uart_rx_start_dma,
  .rx_write_index = uart_rx_write_index,
#else
  .rx_start_dma   = NULL,
  .rx_write_index = NULL,
#endif
  .rx_stop        = uart_rx_stop,
  .shutdown       = uart_shutdown
};

static os_result stm32h7_uart_probe(
    const os_device_desc *dev,
    const struct stm32h7_uart_driver_config *hw_cfg)
{
  stm32h7_uart_port *port = NULL;
  os_uart_port *fport;
  os_result rc;
  uint32_t i;

  if (dev == NULL || hw_cfg == NULL ||
      hw_cfg->instance == NULL || hw_cfg->hal_periph_clk == 0u)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  for (i = 0u; i < STM32H7_MAX_UART_PORTS; i++)
    {
      if (g_uart_ports[i].in_use &&
          g_uart_ports[i].hw_cfg != NULL &&
          g_uart_ports[i].hw_cfg->instance == hw_cfg->instance)
        {
          port = &g_uart_ports[i];
          break;
        }
      if (!g_uart_ports[i].in_use && port == NULL)
        {
          port = &g_uart_ports[i];
        }
    }

  if (port == NULL)
    {
      return UART_RES(OS_NO_MEMORY);
    }

  memset(port, 0, sizeof(*port));
  port->lock                = SP_UNLOCKED;
  port->backend.ops         = &g_stm32h7_uart_ops;
  port->irq_listener.on_irq = on_uart_irq;
#ifdef CONFIG_OS_DMA
  port->rx_dma_listener.on_dma_event = on_rx_dma_event;
  port->tx_dma_listener.on_dma_event = on_tx_dma_event;
#endif
  port->dev                 = dev;
  port->hw_cfg              = hw_cfg;
  port->hal.Instance        = hw_cfg->instance;

  disable_rx_irqs(&port->hal);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TXE);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TC);

  rc = os_device_irq_attach(dev, 0u, &port->irq_listener);
  if (rc.code != OS_OK)
    {
      return rc;
    }

  fport = os_uart_backend_register(dev, &port->backend);
  if (fport == NULL)
    {
      /* H9: Roll back attached NVIC handler if family registration fails */
      stm32h7_irq_detach(hw_cfg->irqn);
      memset(port, 0, sizeof(*port));
      return UART_RES(OS_CONFIG_CONFLICT);
    }

  port->family_port = fport;
  port->in_use = true;
  return OS_RESULT_OK;
}

OS_DRIVER(stm32h7_uart_driver,
          struct stm32h7_uart_driver_config,
          stm32h7_uart_probe);
