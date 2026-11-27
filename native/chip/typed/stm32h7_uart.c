/* STM32H7 family HAL/LL circular-DMA & IRQ Typed UART driver */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/backend/uart.h>
#include <nuttx/typed/dma.h>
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
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_usart.h"

#define STM32H7_MAX_UART_PORTS 11u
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
  os_dma_stream                            tx_dma_stream;
  os_dma_mapping_info                      tx_dma_seg;
#endif
  const os_device_desc                    *dev;
  const struct stm32h7_uart_driver_config *hw_cfg;
  os_uart_port                            *family_port;
  UART_HandleTypeDef                       hal;
  spinlock_t                               lock;
  uint8_t                                 *rx_ring;
  uint32_t                                 rx_ring_bytes;
  volatile uint32_t                        rx_irq_wr;
  const uint8_t                           *tx_buf;
  uint32_t                                 tx_len;
  uint32_t                                 tx_sent;
  uint8_t                                  data_bits;
  bool                                     use_rx_dma;
  bool                                     use_tx_dma;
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
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->tx_running || !port->use_tx_dma)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  LL_USART_DisableDMAReq_TX(port->hal.Instance);

  if ((events & STM32H7_DMA_EV_ERROR) != 0u)
    {
      uint32_t seg_done =
          stm32h7_dma_stop_sync(&port->tx_dma_tok, port->tx_dma_seg.length);
      (void)os_dma_stream_complete_step(&port->tx_dma_stream, seg_done, true);
      os_dma_stream_close(&port->tx_dma_stream);
      port->tx_sent += seg_done;
      port->tx_running = false;
      done_notify = true;
      spin_unlock_irqrestore(&port->lock, flags);
      if (done_notify && port->family_port != NULL)
        {
          os_uart_backend_tx_done(port->family_port);
        }
      return;
    }

  (void)os_dma_stream_complete_step(&port->tx_dma_stream,
                                    port->tx_dma_seg.length, true);
  port->tx_sent += port->tx_dma_seg.length;

  if (port->tx_sent < port->tx_len)
    {
      uintptr_t tdr = LL_USART_DMA_GetRegAddr(
          port->hal.Instance, LL_USART_DMA_REG_DATA_TRANSMIT);
      uint32_t step_len;

      memset(&port->tx_dma_seg, 0, sizeof(port->tx_dma_seg));
      if (os_dma_stream_next(&port->tx_dma_stream,
                             &port->tx_dma_seg).code == OS_OK)
        {
          step_len = port->tx_dma_seg.length;
          if (stm32h7_dma_start_oneshot(
                  &port->tx_dma_tok, true, true,
                  tdr, port->tx_dma_seg.bus_addr,
                  step_len, &port->tx_dma_listener).code == OS_OK)
            {
              LL_USART_EnableDMAReq_TX(port->hal.Instance);
              spin_unlock_irqrestore(&port->lock, flags);
              return;
            }
        }

      os_dma_stream_close(&port->tx_dma_stream);
      port->tx_running = false;
      done_notify = true;
    }
  else
    {
      os_dma_stream_close(&port->tx_dma_stream);
      if (__HAL_UART_GET_FLAG(&port->hal, UART_FLAG_TC))
        {
          __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
          port->tx_running = false;
          done_notify = true;
        }
      else
        {
          __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TC);
        }
    }

  spin_unlock_irqrestore(&port->lock, flags);

  if (done_notify && port->family_port != NULL)
    {
      os_uart_backend_tx_done(port->family_port);
    }
}
#endif /* CONFIG_OS_DMA */

static void on_uart_irq(os_irq_listener *irq_self)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(irq_self, stm32h7_uart_port, irq_listener);
  UART_HandleTypeDef *huart = &port->hal;
  uint32_t step_limit;
  bool notify_tx_done = false;
  irqstate_t flags;

  if (huart->Instance == NULL)
    {
      return;
    }

  step_limit = port->rx_ring_bytes > 2u ? (port->rx_ring_bytes / 2u) : 1u;

  for (;;)
    {
      uint32_t rx_flags = 0u;
      bool notify_rx = false;
      uint32_t pushed = 0u;

      flags = spin_lock_irqsave(&port->lock);

      if (port->rx_running)
        {
          if (port->use_rx_dma)
            {
              bool err = has_rx_errors(huart);
              bool idle = __HAL_UART_GET_IT_SOURCE(huart, UART_IT_IDLE) != RESET &&
                          __HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE);
              if (err)
                {
                  clear_rx_errors(huart);
                  rx_flags |= OS_UART_RX_ERROR;
                  notify_rx = true;
                }
              if (idle)
                {
                  __HAL_UART_CLEAR_IDLEFLAG(huart);
                  rx_flags |= OS_UART_RX_IDLE_END;
                  notify_rx = true;
                }
            }
          else
            {
              while (pushed < step_limit)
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
                      notify_rx = true;
                    }
                  if (has_byte)
                    {
                      uint8_t b = LL_USART_ReceiveData8(huart->Instance);
                      if (port->data_bits == 7u)
                        {
                          b &= 0x7Fu;
                        }
                      port->rx_ring[port->rx_irq_wr] = b;
                      port->rx_irq_wr =
                          (port->rx_irq_wr + 1u) % port->rx_ring_bytes;
                      pushed++;
                      notify_rx = true;
                    }
                }

              if (__HAL_UART_GET_IT_SOURCE(huart, UART_IT_IDLE) != RESET &&
                  __HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE) &&
                  !__HAL_UART_GET_FLAG(huart, UART_FLAG_RXNE))
                {
                  __HAL_UART_CLEAR_IDLEFLAG(huart);
                  rx_flags |= OS_UART_RX_IDLE_END;
                  notify_rx = true;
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

      if (notify_rx && port->family_port != NULL)
        {
          os_uart_backend_rx_event(port->family_port, rx_flags);
        }

      if (pushed < step_limit || port->use_rx_dma)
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

static os_result uart_rx_start(os_uart_backend *hw,
                               uint8_t *ring,
                               uint32_t ring_bytes)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  irqstate_t flags;

  if (ring == NULL || ring_bytes == 0u)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->configured || port->rx_running)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  port->rx_ring = ring;
  port->rx_ring_bytes = ring_bytes;
  port->rx_irq_wr = 0u;
  clear_rx_errors(&port->hal);
  __HAL_UART_CLEAR_IDLEFLAG(&port->hal);

#ifdef CONFIG_OS_DMA
  if (port->hw_cfg->rx_dma != NULL)
    {
      uintptr_t rdr = LL_USART_DMA_GetRegAddr(
          port->hal.Instance, LL_USART_DMA_REG_DATA_RECEIVE);
      os_result rc;

      if (ring_bytes > UINT16_MAX)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return UART_RES(OS_INVALID_ARGUMENT);
        }

      rc = os_device_dma_token(port->dev, 0u, &port->rx_dma_tok);
      if (rc.code != OS_OK)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return rc;
        }

      rc = stm32h7_dma_start_circular_rx(&port->rx_dma_tok, rdr,
                                         (uintptr_t)ring, ring_bytes,
                                         &port->rx_dma_listener);
      if (rc.code != OS_OK)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return rc;
        }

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
#endif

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

static uint32_t uart_rx_write_index(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);

  if (!port->rx_running || port->rx_ring_bytes == 0u)
    {
      return 0u;
    }

#ifdef CONFIG_OS_DMA
  if (port->use_rx_dma)
    {
      uint32_t ndtr = stm32h7_dma_get_ndtr(&port->rx_dma_tok);
      if (ndtr == 0u || ndtr > port->rx_ring_bytes)
        {
          return 0u;
        }
      return (port->rx_ring_bytes - ndtr) % port->rx_ring_bytes;
    }
#endif

  return port->rx_irq_wr;
}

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

static os_result uart_tx_start(os_uart_backend *hw,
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
  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);

#ifdef CONFIG_OS_DMA
  if (port->hw_cfg->tx_dma != NULL)
    {
      uint32_t tx_dma_idx = port->hw_cfg->rx_dma != NULL ? 1u : 0u;
      uintptr_t tdr = LL_USART_DMA_GetRegAddr(
          port->hal.Instance, LL_USART_DMA_REG_DATA_TRANSMIT);
      os_result rc;

      rc = os_device_dma_token(port->dev, tx_dma_idx, &port->tx_dma_tok);
      if (rc.code != OS_OK)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return rc;
        }

      rc = os_dma_stream_init_tx(&port->tx_dma_stream,
                                 (uint8_t)port->hw_cfg->tx_dma->master_id,
                                 buf, len, 1u, UINT16_MAX, true);
      if (rc.code != OS_OK)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return rc;
        }

      memset(&port->tx_dma_seg, 0, sizeof(port->tx_dma_seg));
      rc = os_dma_stream_next(&port->tx_dma_stream, &port->tx_dma_seg);
      if (rc.code != OS_OK)
        {
          os_dma_stream_close(&port->tx_dma_stream);
          spin_unlock_irqrestore(&port->lock, flags);
          return rc;
        }

      rc = stm32h7_dma_start_oneshot(&port->tx_dma_tok, true, true,
                                     tdr, port->tx_dma_seg.bus_addr,
                                     port->tx_dma_seg.length,
                                     &port->tx_dma_listener);
      if (rc.code != OS_OK)
        {
          os_dma_stream_close(&port->tx_dma_stream);
          spin_unlock_irqrestore(&port->lock, flags);
          return rc;
        }

      port->use_tx_dma = true;
      port->tx_running = true;
      LL_USART_EnableDMAReq_TX(port->hal.Instance);
      spin_unlock_irqrestore(&port->lock, flags);
      return OS_RESULT_OK;
    }
#endif

  port->use_tx_dma = false;
  port->tx_running = true;
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TXE);
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

static uint32_t uart_tx_stop(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  uint32_t sent;
  bool was_dma = false;
  uint32_t seg_len = 0u;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->tx_running)
    {
      sent = port->tx_sent;
      spin_unlock_irqrestore(&port->lock, flags);
      return sent;
    }

  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TXE);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TC);
  LL_USART_DisableDMAReq_TX(port->hal.Instance);
  was_dma = port->use_tx_dma;
#ifdef CONFIG_OS_DMA
  seg_len = port->tx_dma_seg.length;
#endif
  port->tx_running = false;
  port->use_tx_dma = false;
  spin_unlock_irqrestore(&port->lock, flags);

#ifdef CONFIG_OS_DMA
  if (was_dma)
    {
      uint32_t seg_done = stm32h7_dma_stop_sync(&port->tx_dma_tok, seg_len);
      flags = spin_lock_irqsave(&port->lock);
      (void)os_dma_stream_complete_step(&port->tx_dma_stream, seg_done, true);
      os_dma_stream_close(&port->tx_dma_stream);
      port->tx_sent += seg_done;
      if (port->tx_sent > port->tx_len)
        {
          port->tx_sent = port->tx_len;
        }
      spin_unlock_irqrestore(&port->lock, flags);
    }
#else
  (void)was_dma;
  (void)seg_len;
#endif

  flags = spin_lock_irqsave(&port->lock);
  __HAL_UART_SEND_REQ(&port->hal, UART_TXDATA_FLUSH_REQUEST);
  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
  sent = port->tx_sent;
  spin_unlock_irqrestore(&port->lock, flags);
  return sent;
}

static os_result uart_shutdown(os_uart_backend *hw)
{
  stm32h7_uart_port *port =
      OS_CONTAINER_OF(hw, stm32h7_uart_port, backend);
  bool was_configured;
  irqstate_t flags;

  (void)uart_rx_stop(hw);
  (void)uart_tx_stop(hw);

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
  .rx_start       = uart_rx_start,
  .rx_write_index = uart_rx_write_index,
  .rx_stop        = uart_rx_stop,
  .tx_start       = uart_tx_start,
  .tx_stop        = uart_tx_stop,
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
  port->lock              = SP_UNLOCKED;
  port->backend.ops       = &g_stm32h7_uart_ops;
  port->irq_listener.on_irq = on_uart_irq;
#ifdef CONFIG_OS_DMA
  port->rx_dma_listener.on_dma_event = on_rx_dma_event;
  port->tx_dma_listener.on_dma_event = on_tx_dma_event;
#endif
  port->dev               = dev;
  port->hw_cfg            = hw_cfg;
  port->hal.Instance      = hw_cfg->instance;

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
