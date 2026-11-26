/* STM32H7 family HAL-First multi-instance Typed UART driver (PIO / IRQ / DMA) */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/wqueue.h>
#include <nuttx/typed/backend/uart.h>
#include <nuttx/typed/init.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/provider.h>
#ifdef CONFIG_OS_DMA
#  include <arch/chip/stm32h7_dma.h>
#endif
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/stm32h7_variant.h>
#include <generated/typed/product_profile.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_usart.h"

#ifndef OS_CFG_UARTS_COUNT
#  define OS_CFG_UARTS_COUNT 4u
#endif

#define UART_NONZERO(n) ((n) > 0u ? (n) : 1u)
#define UART_RES(c)     ((os_result){ (c), OS_DOMAIN_UART, 0u, 0u })
#define UART_MAX_SLOTS  16u

struct stm32h7_uart_port
{
  UART_HandleTypeDef            hal;
  spinlock_t                    lock;
  const stm32h7_uart_hw_config *hw_cfg;
  os_device_id                  device_id;
  os_uart_config                actual;
  os_uart_backend_tx_plan       tx;
  os_uart_backend_rx_plan       rx;
  os_uart_backend_rx_slot       rx_slots_copy[UART_MAX_SLOTS];
  os_uart_backend_rx_slot       rx_refill;
#ifdef CONFIG_OS_DMA
  stm32h7_dma_channel          *rx_dma_ch;
  stm32h7_dma_channel          *tx_dma_ch;
  struct work_s                 dma_tx_work;
  struct work_s                 dma_rx_work;
#endif
  struct work_s                 pio_tx_work;
  struct work_s                 pio_rx_work;
  uint32_t                      tx_queued;
  uint32_t                      tx_dma_consumed;
  uint32_t                      tx_status;
  uint32_t                      rx_slot_idx;
  uint32_t                      rx_used;
  uint32_t                      rx_errors;
  bool                          configured;
  bool                          configuring;
  bool                          tx_active;
  bool                          tx_stop;
  bool                          tx_dma_quiescing;
  bool                          rx_active;
  bool                          rx_stop;
  bool                          rx_completing;
  bool                          rx_refill_active;
  bool                          rx_dma_quiescing;
  bool                          rx_idle_flag;
};

static struct stm32h7_uart_port g_ports[UART_NONZERO(OS_CFG_UARTS_COUNT)];
static uint32_t g_port_used;

static void uart_pio_tx_worker(void *arg);
static void uart_pio_rx_worker(void *arg);
#ifdef CONFIG_OS_DMA
static void uart_dma_tx_quiesce_worker(void *arg);
static void uart_dma_rx_quiesce_worker(void *arg);
static bool uart_start_rx_dma_slot_locked(struct stm32h7_uart_port *port);
#endif

static os_result stm32h7_uart_sys_reset(const struct os_platform_boot_desc *boot)
{
  (void)boot;
  memset(g_ports, 0, sizeof(g_ports));
  g_port_used = 0u;
  return OS_RESULT_OK;
}
OS_SYS_INIT(stm32h7_uart_reset, stm32h7_uart_sys_reset,
            OS_INIT_LEVEL_SOC_CORE, 00);

static uint32_t read_hal_rx_errors(UART_HandleTypeDef *huart)
{
  uint32_t err = 0u;
  if (__HAL_UART_GET_FLAG(huart, UART_FLAG_PE))
    {
      err |= OS_UART_ERROR_PARITY;
    }

  if (__HAL_UART_GET_FLAG(huart, UART_FLAG_FE))
    {
      err |= OS_UART_ERROR_FRAMING;
    }

  if (__HAL_UART_GET_FLAG(huart, UART_FLAG_NE))
    {
      err |= OS_UART_ERROR_NOISE;
    }

  if (__HAL_UART_GET_FLAG(huart, UART_FLAG_ORE))
    {
      err |= OS_UART_ERROR_OVERRUN;
    }

  return err;
}

static void clear_hal_rx_errors(UART_HandleTypeDef *huart)
{
  __HAL_UART_CLEAR_FLAG(huart,
                        UART_CLEAR_PEF | UART_CLEAR_FEF |
                        UART_CLEAR_NEF | UART_CLEAR_OREF);
}

static void disable_hal_rx_irqs(UART_HandleTypeDef *huart)
{
  __HAL_UART_DISABLE_IT(huart, UART_IT_RXNE);
  __HAL_UART_DISABLE_IT(huart, UART_IT_IDLE);
  __HAL_UART_DISABLE_IT(huart, UART_IT_PE);
  __HAL_UART_DISABLE_IT(huart, UART_IT_ERR);
}

static void enable_hal_rx_irqs_locked(struct stm32h7_uart_port *port)
{
  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_RXNE);
  if (port->actual.rx_idle_us != 0u)
    {
      __HAL_UART_CLEAR_IDLEFLAG(&port->hal);
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_IDLE);
    }

  if (port->hal.Init.Parity != UART_PARITY_NONE)
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_PE);
    }

  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_ERR);
}

static const os_uart_backend_rx_slot *current_rx_slot(
    const struct stm32h7_uart_port *port)
{
  return port->rx_refill_active ? &port->rx_refill :
                                  &port->rx_slots_copy[port->rx_slot_idx];
}

/* Complete the active RX slot (and any remaining slots if `rx_stop` is set).
 * Precondition: caller set `port->rx_completing = true` under `port->lock` and
 * unlocked `port->lock`. All calls into `os_uart_backend_take_rx_slot` and
 * `os_uart_backend_report_rx` execute with zero spinlocks held.
 */
static void complete_current_rx_slot(struct stm32h7_uart_port *port)
{
  for (;;)
    {
      os_uart_backend_rx_slot next_slot;
      os_uart_backend_rx_progress rep;
      const os_uart_backend_rx_slot *slot;
      uint64_t marker = 0u;
      bool try_refill = false;
      bool have_refill = false;
      bool last_slot;
      bool keep_draining_stop;
#ifdef CONFIG_OS_DMA
      bool start_next_dma = false;
#endif
      irqstate_t flags;

      flags = spin_lock_irqsave(&port->lock);
      if (!port->rx_active)
        {
          port->rx_completing = false;
          spin_unlock_irqrestore(&port->lock, flags);
          return;
        }

      marker = port->rx.producer_marker;
      try_refill = !port->rx_stop && port->rx_errors == 0u &&
                   (port->rx_refill_active ||
                    port->rx_slot_idx + 1u >= port->rx.slot_count);
      spin_unlock_irqrestore(&port->lock, flags);

      if (try_refill)
        {
          memset(&next_slot, 0, sizeof(next_slot));
          have_refill = os_uart_backend_take_rx_slot(
                            port->device_id, marker, &next_slot).code == OS_OK;
        }

      flags = spin_lock_irqsave(&port->lock);
      if (!port->rx_active || port->rx.producer_marker != marker)
        {
          port->rx_completing = false;
          spin_unlock_irqrestore(&port->lock, flags);
          return;
        }

      slot = current_rx_slot(port);
      last_slot = !have_refill &&
                  (port->rx_refill_active ||
                   port->rx_slot_idx + 1u >= port->rx.slot_count);

      memset(&rep, 0, sizeof(rep));
      rep.producer_marker = marker;
      rep.slot = slot->slot;
      rep.valid_bytes = port->rx_used;
      rep.slot_quiesced = 1u;
      rep.idle_end = port->rx_idle_flag ? 1u : 0u;
      rep.error.errors = port->rx_errors;
      rep.producer_quiesced = last_slot ? 1u : 0u;

      port->rx_used = 0u;
      port->rx_errors = 0u;
      port->rx_idle_flag = false;

      if (have_refill)
        {
          port->rx_refill = next_slot;
          port->rx_refill_active = true;
          port->rx_slot_idx = next_slot.slot;
        }
      else if (last_slot)
        {
          port->rx_active = false;
          port->rx_refill_active = false;
          disable_hal_rx_irqs(&port->hal);
          /* LL used because HAL exposes no standalone macro to clear CR3.DMAR */
          LL_USART_DisableDMAReq_RX(port->hal.Instance);
        }
      else
        {
          port->rx_slot_idx++;
        }

      keep_draining_stop = port->rx_active && port->rx_stop;
#ifdef CONFIG_OS_DMA
      if (port->rx_active && !port->rx_stop &&
          port->rx.execution == OS_UART_EXEC_DMA)
        {
          start_next_dma = true;
        }
#endif
      if (!keep_draining_stop
#ifdef CONFIG_OS_DMA
          && !start_next_dma
#endif
         )
        {
          port->rx_completing = false;
          if (port->rx_active && port->rx.execution == OS_UART_EXEC_IRQ)
            {
              enable_hal_rx_irqs_locked(port);
            }
        }

      spin_unlock_irqrestore(&port->lock, flags);

      (void)os_uart_backend_report_rx(port->device_id, &rep);

#ifdef CONFIG_OS_DMA
      if (start_next_dma)
        {
          flags = spin_lock_irqsave(&port->lock);
          if (port->rx_active && !port->rx_stop)
            {
              if (!uart_start_rx_dma_slot_locked(port))
                {
                  port->rx_errors = OS_UART_ERROR_OVERRUN;
                  port->rx_stop = true;
                  spin_unlock_irqrestore(&port->lock, flags);
                  continue;
                }
            }

          keep_draining_stop = port->rx_active && port->rx_stop;
          if (!keep_draining_stop)
            {
              port->rx_completing = false;
            }

          spin_unlock_irqrestore(&port->lock, flags);
        }
#endif
      if (!keep_draining_stop)
        {
          return;
        }
    }
}

static void finish_tx_locked(struct stm32h7_uart_port *port, uint32_t code,
                             bool tc_complete,
                             os_uart_backend_tx_progress *out_rep)
{
  memset(out_rep, 0, sizeof(*out_rep));
  out_rep->marker = port->tx.marker;
  out_rep->status = UART_RES(code);
  out_rep->hardware_quiesced = 1u;
  out_rep->de_released = 1u;
  out_rep->dma_consumed_bytes = port->tx_dma_consumed;
  if (code == OS_OK && tc_complete)
    {
      out_rep->bytes_on_wire = port->tx.length;
      out_rep->progress_valid = 1u;
      out_rep->uart_tc = 1u;
      out_rep->line_complete_ns = os_typed_now_ns();
    }

  port->tx_active = false;
  port->tx_stop = false;
}

static void abort_tx_hw_locked(struct stm32h7_uart_port *port, uint32_t code,
                               os_uart_backend_tx_progress *out_rep)
{
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TXE);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TC);

  /* LL clears CR3.DMAT; USARTv3 RQR.TXFRQ flushes TXFIFO without toggling TE */
  LL_USART_DisableDMAReq_TX(port->hal.Instance);
  if (port->tx_queued > 0u)
    {
      __HAL_UART_SEND_REQ(&port->hal, UART_TXDATA_FLUSH_REQUEST);
    }

  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
  finish_tx_locked(port, code, false, out_rep);
}

/* Drain up to `*io_budget` bytes from RXFIFO until either the FIFO is empty or
 * one RX slot needs completion. Returns true if `port->rx_completing` was set
 * and caller must invoke `complete_current_rx_slot(port)` after unlocking.
 */
static bool poll_rx_fifo_step_locked(struct stm32h7_uart_port *port,
                                     uint32_t *io_budget)
{
  UART_HandleTypeDef *huart = &port->hal;

  if (port->rx_completing)
    {
      return false;
    }

  while (*io_budget > 0u && port->rx_active)
    {
      uint32_t errs = read_hal_rx_errors(huart);
      bool has_byte = __HAL_UART_GET_FLAG(huart, UART_FLAG_RXNE);
      bool idle = port->actual.rx_idle_us != 0u &&
                  __HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE);

      if (port->rx_stop)
        {
          disable_hal_rx_irqs(huart);
          port->rx_completing = true;
          return true;
        }

      if (errs != 0u)
        {
          (*io_budget)--;
          clear_hal_rx_errors(huart);
          if (has_byte)
            {
              /* LL used for single-byte non-blocking FIFO pop */
              (void)LL_USART_ReceiveData8(huart->Instance);
            }

          port->rx_errors |= errs;
          disable_hal_rx_irqs(huart);
          port->rx_completing = true;
          return true;
        }

      if (has_byte)
        {
          const os_uart_backend_rx_slot *slot = current_rx_slot(port);
          uint8_t b = LL_USART_ReceiveData8(huart->Instance);

          (*io_budget)--;
          if (port->actual.data_bits == 7u)
            {
              b &= 0x7fu;
            }

          slot->pio_rx[port->rx_used++] = b;
          if (port->rx_used >= slot->capacity)
            {
              disable_hal_rx_irqs(huart);
              port->rx_completing = true;
              return true;
            }

          continue;
        }

      if (idle)
        {
          __HAL_UART_CLEAR_IDLEFLAG(huart);
          if (port->rx_used > 0u)
            {
              port->rx_idle_flag = true;
              disable_hal_rx_irqs(huart);
              port->rx_completing = true;
              return true;
            }
        }

      break;
    }

  return false;
}

static void drain_rx_fifo_bounded(struct stm32h7_uart_port *port,
                                  uint32_t budget)
{
  while (budget > 0u)
    {
      bool need_complete = false;
      irqstate_t flags = spin_lock_irqsave(&port->lock);

      if (port->rx_active &&
          (port->rx.execution == OS_UART_EXEC_IRQ ||
           port->rx.execution == OS_UART_EXEC_PIO))
        {
          need_complete = poll_rx_fifo_step_locked(port, &budget);
        }
      else
        {
          spin_unlock_irqrestore(&port->lock, flags);
          break;
        }

      spin_unlock_irqrestore(&port->lock, flags);
      if (!need_complete)
        {
          break;
        }

      complete_current_rx_slot(port);
    }
}

static void uart_pio_tx_worker(void *arg)
{
  struct stm32h7_uart_port *port = arg;
  UART_HandleTypeDef *huart = &port->hal;
  os_uart_backend_tx_progress tx_rep;
  uint64_t start_ns = os_typed_now_ns();
  bool report = false;
  bool requeue = false;

  for (;;)
    {
      irqstate_t flags = spin_lock_irqsave(&port->lock);
      if (!port->tx_active || port->tx.execution != OS_UART_EXEC_PIO)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return;
        }

      if (port->tx_stop)
        {
          abort_tx_hw_locked(port, OS_CANCELLED, &tx_rep);
          report = true;
          spin_unlock_irqrestore(&port->lock, flags);
          break;
        }

      {
        uint32_t burst = 16u;
        while (burst-- > 0u && port->tx_queued < port->tx.length &&
               __HAL_UART_GET_FLAG(huart, UART_FLAG_TXE))
          {
            /* LL used for single-byte non-blocking FIFO push */
            LL_USART_TransmitData8(huart->Instance,
                                   port->tx.pio_tx[port->tx_queued++]);
          }
      }

      if (port->tx_queued >= port->tx.length &&
          __HAL_UART_GET_FLAG(huart, UART_FLAG_TC))
        {
          __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_TCF);
          finish_tx_locked(port, OS_OK, true, &tx_rep);
          report = true;
          spin_unlock_irqrestore(&port->lock, flags);
          break;
        }

      spin_unlock_irqrestore(&port->lock, flags);
      if (os_typed_now_ns() - start_ns >= UINT64_C(250000))
        {
          requeue = true;
          break;
        }
    }

  if (requeue)
    {
      irqstate_t flags = spin_lock_irqsave(&port->lock);
      if (port->tx_active && port->tx.execution == OS_UART_EXEC_PIO)
        {
          uint32_t delay = __HAL_UART_GET_FLAG(huart, UART_FLAG_TXE) ? 0u : 1u;
          (void)work_queue(HPWORK, &port->pio_tx_work, uart_pio_tx_worker,
                           port, delay);
        }

      spin_unlock_irqrestore(&port->lock, flags);
    }

  if (report)
    {
      (void)os_uart_backend_report_tx(port->device_id, &tx_rep);
    }
}

static void uart_pio_rx_worker(void *arg)
{
  struct stm32h7_uart_port *port = arg;
  irqstate_t flags;

  drain_rx_fifo_bounded(port, 256u);

  flags = spin_lock_irqsave(&port->lock);
  if (port->rx_active && port->rx.execution == OS_UART_EXEC_PIO)
    {
      uint32_t delay = __HAL_UART_GET_FLAG(&port->hal, UART_FLAG_RXNE) ?
                       0u : 1u;
      (void)work_queue(HPWORK, &port->pio_rx_work, uart_pio_rx_worker, port,
                       delay);
    }

  spin_unlock_irqrestore(&port->lock, flags);
}

#ifdef CONFIG_OS_DMA
static void pause_rx_dma_locked(struct stm32h7_uart_port *port)
{
  LL_USART_DisableDMAReq_RX(port->hal.Instance);
  disable_hal_rx_irqs(&port->hal);
  port->rx_dma_quiescing = true;
  stm32h7_dma_abort_async(port->rx_dma_ch);
}

/* Prepare settled RX DMA slot state under `port->lock`. Returns true if caller
 * must call `complete_current_rx_slot(port)` after unlocking `port->lock`.
 */
static bool prepare_rx_dma_completion_locked(struct stm32h7_uart_port *port)
{
  const os_uart_backend_rx_slot *slot = current_rx_slot(port);
  uint32_t rem = stm32h7_dma_remaining(port->rx_dma_ch);
  uint32_t errs = read_hal_rx_errors(&port->hal);

  stm32h7_dma_mark_inactive(port->rx_dma_ch);
  port->rx_dma_quiescing = false;

  if (errs != 0u)
    {
      clear_hal_rx_errors(&port->hal);
      port->rx_errors |= errs;
    }

  if (port->actual.rx_idle_us != 0u &&
      __HAL_UART_GET_FLAG(&port->hal, UART_FLAG_IDLE) &&
      !__HAL_UART_GET_FLAG(&port->hal, UART_FLAG_RXNE))
    {
      __HAL_UART_CLEAR_IDLEFLAG(&port->hal);
      port->rx_idle_flag = true;
    }

  if (rem > slot->capacity)
    {
      port->rx_errors |= OS_UART_ERROR_OVERRUN;
    }

  /* Preserve already-received valid prefix bytes even when a line error occurs */
  port->rx_used = rem <= slot->capacity ? (slot->capacity - rem) : 0u;

  if (!port->rx_stop && port->rx_used == 0u && port->rx_idle_flag &&
      port->rx_errors == 0u)
    {
      port->rx_idle_flag = false;
      if (!uart_start_rx_dma_slot_locked(port))
        {
          port->rx_errors = OS_UART_ERROR_OVERRUN;
          port->rx_stop = true;
          port->rx_completing = true;
          return true;
        }

      return false;
    }

  port->rx_completing = true;
  return true;
}

static void on_rx_dma_event(void *arg, bool transfer_error)
{
  struct stm32h7_uart_port *port = arg;
  bool need_complete = false;
  bool quiesce = false;
  irqstate_t flags = spin_lock_irqsave(&port->lock);

  if (port->rx_active && port->rx.execution == OS_UART_EXEC_DMA &&
      !port->rx_completing)
    {
      if (transfer_error)
        {
          port->rx_errors |= OS_UART_ERROR_OVERRUN;
        }

      LL_USART_DisableDMAReq_RX(port->hal.Instance);
      disable_hal_rx_irqs(&port->hal);
      if (stm32h7_dma_is_settled(port->rx_dma_ch))
        {
          need_complete = prepare_rx_dma_completion_locked(port);
        }
      else if (!port->rx_dma_quiescing)
        {
          pause_rx_dma_locked(port);
          quiesce = true;
        }
    }

  spin_unlock_irqrestore(&port->lock, flags);
  if (need_complete)
    {
      complete_current_rx_slot(port);
    }

  if (quiesce)
    {
      (void)work_queue(HPWORK, &port->dma_rx_work, uart_dma_rx_quiesce_worker,
                       port, 0);
    }
}

static void on_tx_dma_event(void *arg, bool transfer_error)
{
  struct stm32h7_uart_port *port = arg;
  os_uart_backend_tx_progress tx_rep;
  bool report = false;
  bool quiesce = false;
  irqstate_t flags = spin_lock_irqsave(&port->lock);

  if (port->tx_active && port->tx.execution == OS_UART_EXEC_DMA)
    {
      if (transfer_error)
        {
          port->tx_status = OS_IO_ERROR;
        }

      LL_USART_DisableDMAReq_TX(port->hal.Instance);
      if (!transfer_error && !port->tx_stop && !port->tx_dma_quiescing &&
          stm32h7_dma_is_settled(port->tx_dma_ch))
        {
          /* Normal DMA TC completion: hardware EN is already 0. Arm UART TC
           * directly in ISR without spurious DMA Abort or HPWORK hop.
           */
          stm32h7_dma_mark_inactive(port->tx_dma_ch);
          port->tx_dma_consumed = port->tx.length;
          port->tx_queued = port->tx.length;
          if (__HAL_UART_GET_FLAG(&port->hal, UART_FLAG_TC))
            {
              __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
              finish_tx_locked(port, OS_OK, true, &tx_rep);
              report = true;
            }
          else
            {
              __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TC);
            }
        }
      else if (!port->tx_dma_quiescing)
        {
          port->tx_dma_quiescing = true;
          stm32h7_dma_abort_async(port->tx_dma_ch);
          quiesce = true;
        }
    }

  spin_unlock_irqrestore(&port->lock, flags);
  if (report)
    {
      (void)os_uart_backend_report_tx(port->device_id, &tx_rep);
    }

  if (quiesce)
    {
      (void)work_queue(HPWORK, &port->dma_tx_work, uart_dma_tx_quiesce_worker,
                       port, 0);
    }
}

static void uart_dma_tx_quiesce_worker(void *arg)
{
  struct stm32h7_uart_port *port = arg;
  os_uart_backend_tx_progress tx_rep;
  uint32_t rem;
  bool report = false;
  irqstate_t flags = spin_lock_irqsave(&port->lock);

  if (!port->tx_active || !port->tx_dma_quiescing)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  if (!stm32h7_dma_is_settled(port->tx_dma_ch))
    {
      spin_unlock_irqrestore(&port->lock, flags);
      (void)work_queue(HPWORK, &port->dma_tx_work, uart_dma_tx_quiesce_worker,
                       port, 0);
      return;
    }

  rem = stm32h7_dma_remaining(port->tx_dma_ch);
  stm32h7_dma_mark_inactive(port->tx_dma_ch);
  port->tx_dma_quiescing = false;
  port->tx_dma_consumed = rem <= port->tx.length ? (port->tx.length - rem) : 0u;
  port->tx_queued = port->tx_dma_consumed;

  if (port->tx_stop || port->tx_status != OS_OK || port->tx_dma_consumed == 0u)
    {
      abort_tx_hw_locked(port, port->tx_stop ? OS_CANCELLED : port->tx_status,
                         &tx_rep);
      report = true;
    }
  else if (__HAL_UART_GET_FLAG(&port->hal, UART_FLAG_TC))
    {
      __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);
      finish_tx_locked(port, OS_OK, true, &tx_rep);
      report = true;
    }
  else
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TC);
    }

  spin_unlock_irqrestore(&port->lock, flags);
  if (report)
    {
      (void)os_uart_backend_report_tx(port->device_id, &tx_rep);
    }
}

static void uart_dma_rx_quiesce_worker(void *arg)
{
  struct stm32h7_uart_port *port = arg;
  bool need_complete;
  irqstate_t flags = spin_lock_irqsave(&port->lock);

  if (!port->rx_active || port->rx_completing || !port->rx_dma_quiescing)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  if (!stm32h7_dma_is_settled(port->rx_dma_ch))
    {
      spin_unlock_irqrestore(&port->lock, flags);
      (void)work_queue(HPWORK, &port->dma_rx_work, uart_dma_rx_quiesce_worker,
                       port, 0);
      return;
    }

  need_complete = prepare_rx_dma_completion_locked(port);
  spin_unlock_irqrestore(&port->lock, flags);
  if (need_complete)
    {
      complete_current_rx_slot(port);
    }
}

static bool uart_start_rx_dma_slot_locked(struct stm32h7_uart_port *port)
{
  const os_uart_backend_rx_slot *slot = current_rx_slot(port);

  /* LL used to obtain RDR peripheral address without mutating HAL RxState */
  uintptr_t rdr = LL_USART_DMA_GetRegAddr(port->hal.Instance,
                                          LL_USART_DMA_REG_DATA_RECEIVE);

  if (stm32h7_dma_start(port->rx_dma_ch, rdr, slot->dma.bus_addr,
                        slot->capacity, on_rx_dma_event, port).code != OS_OK)
    {
      return false;
    }

  if (port->actual.rx_idle_us != 0u)
    {
      __HAL_UART_CLEAR_IDLEFLAG(&port->hal);
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_IDLE);
    }

  if (port->hal.Init.Parity != UART_PARITY_NONE)
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_PE);
    }

  __HAL_UART_ENABLE_IT(&port->hal, UART_IT_ERR);
  LL_USART_EnableDMAReq_RX(port->hal.Instance);
  return true;
}
#endif /* CONFIG_OS_DMA */

static void stm32h7_uart_isr(void *arg)
{
  struct stm32h7_uart_port *port = arg;
  UART_HandleTypeDef *huart;
  os_uart_backend_tx_progress tx_rep;
  bool rx_irq_mode = false;
  bool tx_report = false;
#ifdef CONFIG_OS_DMA
  bool dma_quiesce = false;
#endif
  irqstate_t flags;

  if (port == NULL || port->hal.Instance == NULL)
    {
      return;
    }

  huart = &port->hal;
  flags = spin_lock_irqsave(&port->lock);

  if (port->rx_active && port->rx.execution == OS_UART_EXEC_IRQ)
    {
      rx_irq_mode = true;
    }
#ifdef CONFIG_OS_DMA
  else if (port->rx_active && port->rx.execution == OS_UART_EXEC_DMA &&
           !port->rx_dma_quiescing && !port->rx_completing)
    {
      uint32_t errs = read_hal_rx_errors(huart);
      bool idle = __HAL_UART_GET_IT_SOURCE(huart, UART_IT_IDLE) != RESET &&
                  __HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE);
      if (idle && errs == 0u && __HAL_UART_GET_FLAG(huart, UART_FLAG_RXNE))
        {
          /* Next burst already entered RXFIFO and is being drained by DMA;
           * clear IDLECF and let hardware re-raise IDLE when burst ends.
           */
          __HAL_UART_CLEAR_IDLEFLAG(huart);
        }
      else if (errs != 0u || idle)
        {
          if (idle)
            {
              __HAL_UART_CLEAR_IDLEFLAG(huart);
            }

          port->rx_idle_flag = idle;
          port->rx_errors |= errs;
          pause_rx_dma_locked(port);
          dma_quiesce = true;
        }
    }
#endif

  if (port->tx_active && port->tx.execution == OS_UART_EXEC_IRQ &&
      __HAL_UART_GET_IT_SOURCE(huart, UART_IT_TXE) != RESET &&
      __HAL_UART_GET_FLAG(huart, UART_FLAG_TXE))
    {
      while (!port->tx_stop && port->tx_queued < port->tx.length &&
             __HAL_UART_GET_FLAG(huart, UART_FLAG_TXE))
        {
          LL_USART_TransmitData8(huart->Instance,
                                 port->tx.pio_tx[port->tx_queued++]);
        }

      if (port->tx_stop || port->tx_queued >= port->tx.length)
        {
          __HAL_UART_DISABLE_IT(huart, UART_IT_TXE);
          __HAL_UART_ENABLE_IT(huart, UART_IT_TC);
        }
    }

  if (port->tx_active &&
      __HAL_UART_GET_IT_SOURCE(huart, UART_IT_TC) != RESET &&
      __HAL_UART_GET_FLAG(huart, UART_FLAG_TC))
    {
      __HAL_UART_DISABLE_IT(huart, UART_IT_TC);
      __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_TCF);
      finish_tx_locked(port,
                       port->tx_stop ? OS_CANCELLED : port->tx_status,
                       !port->tx_stop && port->tx_status == OS_OK,
                       &tx_rep);
      tx_report = true;
    }

  spin_unlock_irqrestore(&port->lock, flags);

  if (rx_irq_mode)
    {
      drain_rx_fifo_bounded(port, 16u);
    }

  if (tx_report)
    {
      (void)os_uart_backend_report_tx(port->device_id, &tx_rep);
    }

#ifdef CONFIG_OS_DMA
  if (dma_quiesce)
    {
      (void)work_queue(HPWORK, &port->dma_rx_work, uart_dma_rx_quiesce_worker,
                       port, 0);
    }
#endif
}

static os_result uart_describe(void *context, os_uart_capabilities *out)
{
  struct stm32h7_uart_port *port = context;
  uint32_t ker_hz;

  if (port == NULL || out == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  ker_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  if (ker_hz == 0u)
    {
      return UART_RES(OS_UNAVAILABLE);
    }

  memset(out, 0, sizeof(*out));
  out->flags = OS_UART_CAP_RTS_CTS | OS_UART_CAP_IDLE_DETECT |
               OS_UART_CAP_RX_STOP;
  out->baudrate_min = (ker_hz + 65534u) / 65535u;
  out->baudrate_max = ker_hz / 16u;
  out->data_bits_mask = (1u << 7) | (1u << 8);
  out->rx_ring_max_bytes = 65536u;
  out->rx_chunk_max_bytes = 65535u;
  out->max_tx_bytes = 65535u;
  out->max_requests = 16u;
  out->max_packet_bytes = 4096u;
  out->packet_pool_max_count = 16u;
  return UART_RES(OS_OK);
}

/* Wait for USARTv3 TEACK/REACK after HAL_UARTEx_*Fifo* toggles CR1.UE */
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

static os_result uart_configure(void *context, const os_uart_config *desired,
                                os_uart_config *actual)
{
  struct stm32h7_uart_port *port = context;
  uint32_t ker_hz;
  uint32_t div;
  uint32_t real_baud;
  uint32_t err_baud;
  uint32_t word_len;
  HAL_StatusTypeDef hal_rc;
  irqstate_t flags;

  if (port == NULL || desired == NULL || actual == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  if ((desired->data_bits != 7u && desired->data_bits != 8u) ||
      desired->parity > OS_UART_PARITY_ODD ||
      (desired->stop_half_bits != 2u && desired->stop_half_bits != 3u &&
       desired->stop_half_bits != 4u) ||
      desired->flow_control > OS_UART_FLOW_RTS_CTS ||
      desired->rs485_mode != OS_UART_RS485_OFF)
    {
      return UART_RES(OS_UNSUPPORTED);
    }

  ker_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  if (ker_hz == 0u || desired->baudrate == 0u ||
      UINT64_C(16) * desired->baudrate > ker_hz ||
      UINT64_C(65535) * desired->baudrate < ker_hz)
    {
      return UART_RES(OS_UNSUPPORTED);
    }

  div = (ker_hz + desired->baudrate / 2u) / desired->baudrate;
  real_baud = (ker_hz + div / 2u) / div;
  err_baud = real_baud > desired->baudrate ?
             (real_baud - desired->baudrate) :
             (desired->baudrate - real_baud);
  if ((uint64_t)err_baud * 50u > desired->baudrate)
    {
      return UART_RES(OS_UNSUPPORTED);
    }

  if (desired->parity == OS_UART_PARITY_NONE)
    {
      word_len = desired->data_bits == 7u ? UART_WORDLENGTH_7B :
                                            UART_WORDLENGTH_8B;
    }
  else
    {
      word_len = desired->data_bits == 7u ? UART_WORDLENGTH_8B :
                                            UART_WORDLENGTH_9B;
    }

  flags = spin_lock_irqsave(&port->lock);
  if (port->tx_active || port->rx_active || port->rx_completing ||
      port->configuring)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_BUSY);
    }

  port->configuring = true;
  port->configured = false;
  port->hal.Instance = port->hw_cfg->instance;
  port->hal.Init = port->hw_cfg->init_defaults;
  port->hal.AdvancedInit = port->hw_cfg->adv_defaults;
  port->hal.Init.BaudRate = desired->baudrate;
  port->hal.Init.WordLength = word_len;
  port->hal.Init.StopBits = desired->stop_half_bits == 2u ? UART_STOPBITS_1 :
                            desired->stop_half_bits == 3u ? UART_STOPBITS_1_5 :
                                                            UART_STOPBITS_2;
  port->hal.Init.Parity = desired->parity == OS_UART_PARITY_NONE ?
                          UART_PARITY_NONE :
                          desired->parity == OS_UART_PARITY_EVEN ?
                          UART_PARITY_EVEN : UART_PARITY_ODD;
  port->hal.Init.HwFlowCtl = desired->flow_control == OS_UART_FLOW_RTS_CTS ?
                             UART_HWCONTROL_RTS_CTS : UART_HWCONTROL_NONE;
  spin_unlock_irqrestore(&port->lock, flags);

  /* Drain early polling console right before HAL_UART_Init takes over UE/BRR */
  stm32h7_early_uart_release((uintptr_t)port->hw_cfg->instance);

  /* Execute millisecond-timeout `HAL_UART_Init` outside IRQ spinlock */
  hal_rc = HAL_UART_Init(&port->hal);
  if (hal_rc == HAL_OK)
    {
      if (port->hw_cfg->enable_fifo != 0u)
        {
          hal_rc = HAL_UARTEx_SetTxFifoThreshold(&port->hal,
                                                 port->hw_cfg->tx_fifo_thresh);
          if (hal_rc == HAL_OK)
            {
              hal_rc = HAL_UARTEx_SetRxFifoThreshold(
                  &port->hal, port->hw_cfg->rx_fifo_thresh);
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

  flags = spin_lock_irqsave(&port->lock);
  port->configuring = false;
  if (hal_rc != HAL_OK)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      stm32h7_early_uart_notify_driver_active(
          (uintptr_t)port->hw_cfg->instance, false);
      return UART_RES(OS_IO_ERROR);
    }

  port->actual = *desired;
  port->actual.baudrate = real_baud;
  port->configured = true;
  *actual = port->actual;
  spin_unlock_irqrestore(&port->lock, flags);
  stm32h7_early_uart_notify_driver_active((uintptr_t)port->hw_cfg->instance,
                                          true);
  return UART_RES(OS_OK);
}

static os_result uart_start_tx(void *context,
                               const os_uart_backend_tx_plan *plan)
{
  struct stm32h7_uart_port *port = context;
  irqstate_t flags;

  if (port == NULL || plan == NULL || plan->length == 0u ||
      plan->length > UINT16_MAX)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->configured || port->configuring || port->tx_active)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  port->tx = *plan;
  port->tx_queued = 0u;
  port->tx_dma_consumed = 0u;
  port->tx_status = OS_OK;
  port->tx_stop = false;
  port->tx_dma_quiescing = false;
  __HAL_UART_CLEAR_FLAG(&port->hal, UART_CLEAR_TCF);

  if (plan->execution == OS_UART_EXEC_DMA)
    {
#ifdef CONFIG_OS_DMA
      stm32h7_dma_channel *ch = plan->dma_token;

      /* LL used to obtain TDR peripheral address without mutating HAL gState */
      uintptr_t tdr = LL_USART_DMA_GetRegAddr(port->hal.Instance,
                                              LL_USART_DMA_REG_DATA_TRANSMIT);
      if (ch == NULL ||
          stm32h7_dma_start(ch, tdr, plan->dma.bus_addr, plan->length,
                            on_tx_dma_event, port).code != OS_OK)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return UART_RES(OS_IO_ERROR);
        }

      port->tx_dma_ch = ch;
      port->tx_active = true;
      LL_USART_EnableDMAReq_TX(port->hal.Instance);
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_OK);
#else
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_UNSUPPORTED);
#endif
    }

  if (plan->pio_tx == NULL)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  port->tx_active = true;
  if (plan->execution == OS_UART_EXEC_IRQ)
    {
      __HAL_UART_ENABLE_IT(&port->hal, UART_IT_TXE);
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_OK);
    }

  if (plan->execution == OS_UART_EXEC_PIO)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      (void)work_queue(HPWORK, &port->pio_tx_work, uart_pio_tx_worker, port, 0);
      return UART_RES(OS_OK);
    }

  port->tx_active = false;
  spin_unlock_irqrestore(&port->lock, flags);
  return UART_RES(OS_UNSUPPORTED);
}

static os_result uart_request_stop_tx(void *context, os_request_id marker)
{
  struct stm32h7_uart_port *port = context;
  os_uart_backend_tx_progress tx_rep;
  irqstate_t flags;
#ifdef CONFIG_OS_DMA
  bool dma_quiesce = false;
#endif
  bool report = false;

  if (port == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->tx_active || port->tx.marker != marker)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_NOT_FOUND);
    }

  port->tx_stop = true;
#ifdef CONFIG_OS_DMA
  if (port->tx.execution == OS_UART_EXEC_DMA && !port->tx_dma_quiescing)
    {
      LL_USART_DisableDMAReq_TX(port->hal.Instance);
      port->tx_dma_quiescing = true;
      stm32h7_dma_abort_async(port->tx_dma_ch);
      dma_quiesce = true;
    }
  else
#endif
  if (port->tx.execution == OS_UART_EXEC_IRQ)
    {
      abort_tx_hw_locked(port, OS_CANCELLED, &tx_rep);
      report = true;
    }

  spin_unlock_irqrestore(&port->lock, flags);
  if (report)
    {
      (void)os_uart_backend_report_tx(port->device_id, &tx_rep);
    }

#ifdef CONFIG_OS_DMA
  if (dma_quiesce)
    {
      (void)work_queue(HPWORK, &port->dma_tx_work, uart_dma_tx_quiesce_worker,
                       port, 0);
    }
#endif

  return UART_RES(OS_OK);
}

static os_result uart_start_rx(void *context,
                               const os_uart_backend_rx_plan *plan)
{
  struct stm32h7_uart_port *port = context;
  irqstate_t flags;
  uint32_t i;

  if (port == NULL || plan == NULL || plan->slot_count == 0u ||
      plan->slot_count > UART_MAX_SLOTS)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->configured || port->configuring || port->rx_active ||
      port->rx_completing)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(port->configured ? OS_BUSY : OS_INVALID_CONTEXT);
    }

  port->rx = *plan;
  memcpy(port->rx_slots_copy, plan->slots,
         plan->slot_count * sizeof(*plan->slots));
  port->rx.slots = port->rx_slots_copy;
  port->rx_slot_idx = 0u;
  port->rx_used = 0u;
  port->rx_errors = 0u;
  port->rx_stop = false;
  port->rx_completing = false;
  port->rx_refill_active = false;
  port->rx_dma_quiescing = false;
  port->rx_idle_flag = false;

  if (plan->execution == OS_UART_EXEC_DMA)
    {
#ifdef CONFIG_OS_DMA
      stm32h7_dma_channel *ch = plan->dma_token;
      if (ch == NULL)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return UART_RES(OS_CONFIG_CONFLICT);
        }

      port->rx_dma_ch = ch;
      port->rx_active = true;
      if (!uart_start_rx_dma_slot_locked(port))
        {
          port->rx_active = false;
          spin_unlock_irqrestore(&port->lock, flags);
          return UART_RES(OS_IO_ERROR);
        }

      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_OK);
#else
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_UNSUPPORTED);
#endif
    }

  for (i = 0u; i < plan->slot_count; i++)
    {
      if (plan->slots[i].pio_rx == NULL || plan->slots[i].capacity == 0u)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          return UART_RES(OS_INVALID_ARGUMENT);
        }
    }

  port->rx_active = true;
  if (plan->execution == OS_UART_EXEC_IRQ)
    {
      enable_hal_rx_irqs_locked(port);
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_OK);
    }

  if (plan->execution == OS_UART_EXEC_PIO)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      (void)work_queue(HPWORK, &port->pio_rx_work, uart_pio_rx_worker, port, 0);
      return UART_RES(OS_OK);
    }

  port->rx_active = false;
  spin_unlock_irqrestore(&port->lock, flags);
  return UART_RES(OS_UNSUPPORTED);
}

static os_result uart_request_stop_rx(void *context, uint64_t producer_marker)
{
  struct stm32h7_uart_port *port = context;
  irqstate_t flags;
  bool need_complete = false;
#ifdef CONFIG_OS_DMA
  bool dma_quiesce = false;
#endif

  if (port == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (!port->rx_active || port->rx.producer_marker != producer_marker)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_NOT_FOUND);
    }

  port->rx_stop = true;
  if (port->rx_completing)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_OK);
    }

#ifdef CONFIG_OS_DMA
  if (port->rx.execution == OS_UART_EXEC_DMA)
    {
      if (!port->rx_dma_quiescing)
        {
          pause_rx_dma_locked(port);
          dma_quiesce = true;
        }
    }
  else
#endif
    {
      disable_hal_rx_irqs(&port->hal);
      port->rx_completing = true;
      need_complete = true;
    }

  spin_unlock_irqrestore(&port->lock, flags);
  if (need_complete)
    {
      complete_current_rx_slot(port);
    }

#ifdef CONFIG_OS_DMA
  if (dma_quiesce)
    {
      (void)work_queue(HPWORK, &port->dma_rx_work, uart_dma_rx_quiesce_worker,
                       port, 0);
    }
#endif

  return UART_RES(OS_OK);
}

static os_result uart_shutdown(void *context)
{
  struct stm32h7_uart_port *port = context;
  bool was_configured;
  irqstate_t flags;

  if (port == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  (void)work_cancel(HPWORK, &port->pio_tx_work);
  (void)work_cancel(HPWORK, &port->pio_rx_work);
#ifdef CONFIG_OS_DMA
  (void)work_cancel(HPWORK, &port->dma_tx_work);
  (void)work_cancel(HPWORK, &port->dma_rx_work);
#endif

  flags = spin_lock_irqsave(&port->lock);
  if (port->tx_active || port->rx_active || port->rx_completing ||
      port->configuring)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return UART_RES(OS_BUSY);
    }

  if (port->hal.Instance != NULL)
    {
      disable_hal_rx_irqs(&port->hal);
      __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TXE);
      __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TC);
    }

  was_configured = port->configured;
  port->configured = false;
  port->configuring = true;
  spin_unlock_irqrestore(&port->lock, flags);

  /* Retire emergency polling before `HAL_UART_DeInit` disables UE/TE */
  if (port->hw_cfg != NULL && port->hw_cfg->instance != NULL)
    {
      stm32h7_early_uart_notify_driver_active(
          (uintptr_t)port->hw_cfg->instance, false);
    }

  /* Execute `HAL_UART_DeInit` outside IRQ spinlock while APB clock is still ON */
  if (was_configured)
    {
      (void)HAL_UART_DeInit(&port->hal);
    }

  flags = spin_lock_irqsave(&port->lock);
  port->configuring = false;
  spin_unlock_irqrestore(&port->lock, flags);
  return UART_RES(OS_OK);
}

static const os_uart_backend_ops g_stm32h7_uart_ops =
{
  .describe = uart_describe,
  .configure = uart_configure,
  .start_tx = uart_start_tx,
  .request_stop_tx = uart_request_stop_tx,
  .start_rx = uart_start_rx,
  .request_stop_rx = uart_request_stop_rx,
  .shutdown = uart_shutdown
};

static const os_device_resource *find_irq_resource(
    const os_device_boot_desc *dev)
{
  uint32_t i;

  if (dev->resources == NULL)
    {
      return NULL;
    }

  for (i = 0u; i < dev->resource_count; i++)
    {
      if (dev->resources[i].kind == OS_RESOURCE_IRQ)
        {
          return &dev->resources[i];
        }
    }

  return NULL;
}

static os_result stm32h7_uart_probe(const os_device_boot_desc *dev)
{
  const stm32h7_uart_hw_config *hw_cfg;
  const os_device_resource *irq_res;
  struct stm32h7_uart_port *port;

  if (dev == NULL || dev->device_id == 0u || dev->hw_config == NULL)
    {
      return UART_RES(OS_INVALID_ARGUMENT);
    }

  hw_cfg = dev->hw_config;
  if (g_port_used >= UART_NONZERO(OS_CFG_UARTS_COUNT))
    {
      return UART_RES(OS_NO_MEMORY);
    }

  irq_res = find_irq_resource(dev);
  if (hw_cfg->instance == NULL || hw_cfg->hal_periph_clk == 0u ||
      irq_res == NULL || irq_res->config == NULL)
    {
      return UART_RES(OS_CONFIG_CONFLICT);
    }

  port = &g_ports[g_port_used++];
  memset(port, 0, sizeof(*port));
  port->lock = (spinlock_t)SP_UNLOCKED;
  port->hw_cfg = hw_cfg;
  port->device_id = dev->device_id;
  port->hal.Instance = hw_cfg->instance;

  disable_hal_rx_irqs(&port->hal);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TXE);
  __HAL_UART_DISABLE_IT(&port->hal, UART_IT_TC);

  OS_TRY(os_irq_attach(irq_res->provider_device_id, irq_res->config,
                       stm32h7_uart_isr, port));

  return os_uart_backend_register(dev->device_id, &g_stm32h7_uart_ops, port);
}
OS_DRIVER_DEFINE(stm32h7_uart, "st,stm32h7-uart", stm32h7_uart_probe);
