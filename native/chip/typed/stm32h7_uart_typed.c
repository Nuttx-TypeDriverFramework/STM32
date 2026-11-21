/* STM32H723 USART1 owns its IRQ and its two DMA1 streams. */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/clock.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/wqueue.h>
#include <nuttx/typed/backend/uart.h>
#include <nuttx/typed/backend/dma-route.h>
#include <nuttx/typed/platform.h>
#include <arch/board/board.h>
#include <arch/board/ics_h723_uart_private.h>
#include <arch/chip/stm32h7_uart_typed.h>
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/irq.h>

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>

#include "stm32h7xx_hal.h"
#include "drivers/typed/core/internal.h"
#include "drivers/typed/config/internal.h"
#include <generated/typed/product_profile.h>

#if !defined(CONFIG_ARCH_CHIP_STM32H723ZG) || \
    !defined(CONFIG_STM32_HAVE_USART1) || !defined(CONFIG_SCHED_HPWORK)
#  error "typed USART1 needs selected H723ZG, USART1 and HPWORK"
#endif

#define RESULT(c) ((os_result){(c), OS_DOMAIN_UART, 0, 0})
#define NONZERO(n) ((n) == 0 ? 1 : (n))

struct uart_dma_token
{
  DMA_HandleTypeDef hal;
  IRQn_Type irqn;
  uint8_t irq_level;
  bool event;
  os_epoch epoch;
  uint32_t channel_id;
  uint32_t route_id;
  bool reserved;
  bool active;
};

struct stm32h7_uart
{
  UART_HandleTypeDef hal;
  const os_platform_snapshot *snapshot;
  os_descriptor_id descriptor;
  os_uart_config actual;
  os_uart_backend_tx_plan tx;
  os_uart_backend_rx_plan rx;
  os_uart_backend_rx_progress
    rx_reports[NONZERO(OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL)];
  bool rx_report_pending[NONZERO(OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL)];
  os_uart_backend_tx_progress tx_report;
  struct work_s report_work;
  struct work_s pio_tx_work;
  struct work_s pio_rx_work;
  struct work_s dma_tx_work;
  struct work_s dma_rx_work;
  uint32_t tx_queued;
  uint32_t tx_dma_consumed;
  uint32_t tx_status;
  uint32_t rx_slot_index;
  uint32_t rx_used;
  uint32_t rx_errors;
  bool tx_active;
  bool tx_stop;
  bool tx_report_pending;
  uint32_t tx_reporting;
  bool tx_dma_quiescing;
  bool rx_active;
  bool rx_stop;
  uint32_t rx_reporting;
  bool rx_dma_quiescing;
  bool irq_running;
  bool msp_ready;
  bool configured;
};

static struct stm32h7_uart g_uart = { .hal.Instance = DT_ICS_H723_UART_INSTANCE };
static struct uart_dma_token g_rx_dma =
{
  .hal.Instance = DT_ICS_H723_UART_RX_DMA_STREAM,
  .hal.Init.Request = DT_ICS_H723_UART_RX_DMA_REQUEST,
  .hal.Init.Direction = DMA_PERIPH_TO_MEMORY,
  .irqn = DT_ICS_H723_UART_RX_DMA_IRQN,
  .irq_level = DT_ICS_H723_UART_RX_DMA_IRQ_LEVEL
};

static struct uart_dma_token g_tx_dma =
{
  .hal.Instance = DT_ICS_H723_UART_TX_DMA_STREAM,
  .hal.Init.Request = DT_ICS_H723_UART_TX_DMA_REQUEST,
  .hal.Init.Direction = DMA_MEMORY_TO_PERIPH,
  .irqn = DT_ICS_H723_UART_TX_DMA_IRQN,
  .irq_level = DT_ICS_H723_UART_TX_DMA_IRQ_LEVEL
};

static spinlock_t g_uart_hw_lock = SP_UNLOCKED;
static bool g_dma_routes_registered;

static int uart_dma_irq(int irq, void *context, void *arg);
static void report_worker(void *arg);
static void pio_tx_worker(void *arg);
static void pio_rx_worker(void *arg);
static void dma_tx_quiesce_worker(void *arg);
static void dma_rx_quiesce_worker(void *arg);

static void queue_dma_tx_quiesce(void)
{
  if (work_queue(HPWORK, &g_uart.dma_tx_work,
                 dma_tx_quiesce_worker, &g_uart, 1) < 0)
    {
      PANIC();
    }
}

static void queue_dma_rx_quiesce(void)
{
  if (work_queue(HPWORK, &g_uart.dma_rx_work,
                 dma_rx_quiesce_worker, &g_uart, 1) < 0)
    {
      PANIC();
    }
}

/* HAL state can reach READY or ERROR before the stream enable bit clears. */
static bool dma_stream_enabled(const struct uart_dma_token *token)
{
  const DMA_Stream_TypeDef *stream = token->hal.Instance;
  return (stream->CR & DMA_SxCR_EN) != 0;
}

static bool dma_settled(const struct uart_dma_token *token)
{
  HAL_DMA_StateTypeDef state = HAL_DMA_GetState(&token->hal);
  return !dma_stream_enabled(token) &&
         (state == HAL_DMA_STATE_READY || state == HAL_DMA_STATE_ERROR);
}

static void dma_stop_stream(struct uart_dma_token *token)
{
  if (HAL_DMA_GetState(&token->hal) == HAL_DMA_STATE_BUSY)
    {
      /* DMA1 abort completes in its stream IRQ without waiting here. */
      (void)HAL_DMA_Abort_IT(&token->hal);
    }
}

/* HAL invokes these callbacks synchronously inside the locked stream IRQ.
 * Combine simultaneous completion and error before posting a single worker.
 */
static void dma_event(DMA_HandleTypeDef *hal)
{
  struct uart_dma_token *token = hal->Parent;
  token->event = true;
}

static os_result dma_reserve(void *context,
                             const os_dma_route_options *selected,
                             uint32_t constraint_index, os_epoch epoch,
                             os_dma_channel_info *out_info,
                             void **out_token)
{
  struct uart_dma_token *token;
  uint32_t path;
  uint32_t group;
  uint32_t route;
  uint32_t channel;
  uint32_t direction;
  int ret;
  irqstate_t flags;

  if (context != &g_uart || selected == NULL || out_info == NULL ||
      out_token == NULL || out_info->abi.abi_size < sizeof(*out_info) ||
      out_info->abi.abi_major != 1 || constraint_index != 0 || epoch == 0 ||
      !g_dma_routes_registered)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  if (selected->channel_group == DT_ICS_H723_UART_RX_DMA_RESOURCE_ID)
    {
      token = &g_rx_dma;
      path = DT_ICS_H723_UART_RX_PATH_ID;
      group = DT_ICS_H723_UART_RX_DMA_RESOURCE_ID;
      route = DT_ICS_H723_UART_RX_ROUTE_ID;
      channel = DT_ICS_H723_UART_RX_CHANNEL_ID;
      direction = OS_TRANSPORT_DIRECTION_RX;
    }
  else if (selected->channel_group == DT_ICS_H723_UART_TX_DMA_RESOURCE_ID)
    {
      token = &g_tx_dma;
      path = DT_ICS_H723_UART_TX_PATH_ID;
      group = DT_ICS_H723_UART_TX_DMA_RESOURCE_ID;
      route = DT_ICS_H723_UART_TX_ROUTE_ID;
      channel = DT_ICS_H723_UART_TX_CHANNEL_ID;
      direction = OS_TRANSPORT_DIRECTION_TX;
    }
  else
    {
      return RESULT(OS_CONFIG_CONFLICT);
    }

  if (selected->path_id != path || selected->route_id != route ||
      selected->master_id != DT_ICS_H723_UART_DMA_MASTER_ID ||
      selected->direction_mask != direction ||
      selected->width_mask != 1u || selected->burst_bytes != 1u ||
      selected->channel_ids_count != 1)
    {
      return RESULT(OS_CONFIG_CONFLICT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (token->reserved)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  __HAL_RCC_DMA1_CLK_ENABLE();
  if (dma_stream_enabled(token))
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  token->reserved = true;
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);

  token->hal.Init.PeriphInc = DMA_PINC_DISABLE;
  token->hal.Init.MemInc = DMA_MINC_ENABLE;
  token->hal.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  token->hal.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  token->hal.Init.Mode = DMA_NORMAL;
  token->hal.Init.Priority = DMA_PRIORITY_LOW;
  token->hal.Init.FIFOMode = DMA_FIFOMODE_ENABLE;
  token->hal.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_FULL;
  token->hal.Init.MemBurst = DMA_MBURST_SINGLE;
  token->hal.Init.PeriphBurst = DMA_PBURST_SINGLE;
  if (HAL_DMA_Init(&token->hal) == HAL_OK)
    {
      token->hal.Parent = token;
      token->hal.XferCpltCallback = dma_event;
      token->hal.XferErrorCallback = dma_event;
      token->hal.XferAbortCallback = dma_event;
      HAL_NVIC_SetPriority(token->irqn, token->irq_level, 0);
      ret = NVIC_GetPriority(token->irqn) == token->irq_level ?
          irq_attach(ARMV7M_IRQ_NUMBER(token->irqn), uart_dma_irq, token) :
          -EIO;
      if (ret < 0)
        {
          (void)HAL_DMA_DeInit(&token->hal);
        }
    }
  else
    {
      ret = -EIO;
    }

  if (ret < 0)
    {
      flags = spin_lock_irqsave(&g_uart_hw_lock);
      token->reserved = false;
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_IO_ERROR);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  HAL_NVIC_EnableIRQ(token->irqn);
  token->epoch = epoch;
  token->channel_id = channel;
  token->route_id = route;
  token->active = false;
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  out_info->epoch = epoch;
  out_info->channel_group = group;
  out_info->channel_id = channel;
  out_info->master_id = DT_ICS_H723_UART_DMA_MASTER_ID;
  out_info->path_id = path;
  out_info->route_id = route;
  out_info->reservation_id = selected->reservation_id;
  *out_token = token;
  return RESULT(OS_OK);
}

static bool dma_idle_locked(const struct uart_dma_token *token)
{
  return !token->active && !dma_stream_enabled(token) &&
      (token == &g_rx_dma ?
       READ_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAR) == 0 &&
         !g_uart.rx_active &&
         !g_uart.rx_report_pending[g_uart.rx_slot_index] &&
         !g_uart.rx_reporting :
       READ_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAT) == 0 &&
         !g_uart.tx_active && !g_uart.tx_report_pending &&
         !g_uart.tx_reporting);
}

static os_result dma_observe_idle(void *context, void *opaque, bool *out_idle)
{
  struct uart_dma_token *token = opaque;
  irqstate_t flags;
  if (context != &g_uart || out_idle == NULL ||
      (token != &g_rx_dma && token != &g_tx_dma))
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!token->reserved || token->epoch == 0)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_INVALID_CONTEXT);
    }

  *out_idle = dma_idle_locked(token);
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  return RESULT(OS_OK);
}

static os_result dma_release(void *context, void *opaque)
{
  struct uart_dma_token *token = opaque;
  irqstate_t flags;
  if (context != &g_uart || (token != &g_rx_dma && token != &g_tx_dma))
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!token->reserved || token->epoch == 0)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_INVALID_CONTEXT);
    }

  if (!dma_idle_locked(token))
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  token->epoch = 0;
  HAL_NVIC_DisableIRQ(token->irqn);
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  irq_detach(ARMV7M_IRQ_NUMBER(token->irqn));
  (void)HAL_DMA_DeInit(&token->hal);
  flags = spin_lock_irqsave(&g_uart_hw_lock);
  token->reserved = false;
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  return RESULT(OS_OK);
}

static const os_dma_route_backend_ops g_dma_route_ops =
{
  .abi = {sizeof(os_dma_route_backend_ops), 1, 0},
  .reserve = dma_reserve,
  .observe_idle = dma_observe_idle,
  .release = dma_release
};

os_result stm32h7_uart_typed_dma_register_routes(
    const os_platform_snapshot *snapshot)
{
  const os_dma_route_options *rx;
  const os_dma_route_options *tx;
  os_result result;
  if (snapshot == NULL || g_dma_routes_registered)
    {
      return RESULT(OS_CONFIG_CONFLICT);
    }

  result = os_platform_snapshot_get_dma_route(snapshot,
      DT_ICS_H723_UART_RX_DMA_RESOURCE_ID, &rx);
  if (result.code != OS_OK)
    {
      return result;
    }

  result = os_platform_snapshot_get_dma_route(snapshot,
      DT_ICS_H723_UART_TX_DMA_RESOURCE_ID, &tx);
  if (result.code != OS_OK)
    {
      return result;
    }

  if (rx->channel_group != DT_ICS_H723_UART_RX_DMA_RESOURCE_ID ||
      rx->path_id != DT_ICS_H723_UART_RX_PATH_ID ||
      rx->route_id != DT_ICS_H723_UART_RX_ROUTE_ID ||
      tx->channel_group != DT_ICS_H723_UART_TX_DMA_RESOURCE_ID ||
      tx->path_id != DT_ICS_H723_UART_TX_PATH_ID ||
      tx->route_id != DT_ICS_H723_UART_TX_ROUTE_ID)
    {
      return RESULT(OS_CONFIG_CONFLICT);
    }

  result = os_dma_route_provider_register(
      DT_ICS_H723_UART_RX_DMA_RESOURCE_ID, &g_dma_route_ops, &g_uart);
  if (result.code != OS_OK)
    {
      return result;
    }

  result = os_dma_route_provider_register(
      DT_ICS_H723_UART_TX_DMA_RESOURCE_ID, &g_dma_route_ops, &g_uart);
  if (result.code != OS_OK)
    {
      return RESULT(OS_PARTIAL_FAILURE);
    }

  g_dma_routes_registered = true;
  return RESULT(OS_OK);
}

static void queue_report(void)
{
  if (work_queue(HPWORK, &g_uart.report_work, report_worker,
                 &g_uart, 0) < 0)
    {
      /* Losing the only terminal report would release no ownership and
       * strand Close.  Preserve the real failure as a fatal invariant. */
      PANIC();
    }
}

static uint32_t rx_error_bits(uint32_t isr)
{
  return ((isr & USART_ISR_PE) != 0 ? OS_UART_ERROR_PARITY : 0) |
         ((isr & USART_ISR_FE) != 0 ? OS_UART_ERROR_FRAMING : 0) |
         ((isr & USART_ISR_NE) != 0 ? OS_UART_ERROR_NOISE : 0) |
         ((isr & USART_ISR_ORE) != 0 ? OS_UART_ERROR_OVERRUN : 0);
}

static void tx_complete_locked(uint32_t code, bool tc)
{
  os_uart_backend_tx_progress *out = &g_uart.tx_report;
  memset(out, 0, sizeof(*out));
  out->abi.abi_size = sizeof(*out);
  out->abi.abi_major = 1;
  out->marker = g_uart.tx.marker;
  out->status = RESULT(code);
  out->hardware_quiesced = 1;
  out->progress_valid = code != OS_IO_ERROR;
  out->bytes_on_wire = out->progress_valid ? g_uart.tx_queued : 0;
  out->dma_consumed_bytes = g_uart.tx_dma_consumed;
  out->uart_tc = tc;
  out->de_released = 1;
  out->line_complete_ns = 0;
  g_uart.tx_active = false;
  g_uart.tx_report_pending = true;
}

static void rx_complete_locked(bool producer_quiesced)
{
  const os_uart_backend_rx_slot *slot;
  os_uart_backend_rx_progress *out;
  uint32_t index = g_uart.rx_slot_index;
  if (index >= g_uart.rx.slot_count ||
      index >= OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL)
    {
      PANIC();
    }

  slot = &g_uart.rx.slots[index];
  out = &g_uart.rx_reports[index];
  memset(out, 0, sizeof(*out));
  out->abi.abi_size = sizeof(*out);
  out->abi.abi_major = 1;
  out->producer_marker = g_uart.rx.producer_marker;
  out->slot = slot->slot;
  out->valid_bytes = g_uart.rx_used;
  out->slot_quiesced = 1;
  out->producer_quiesced = producer_quiesced;
  out->error.errors = g_uart.rx_errors;
  out->error.count_valid = 0;
  g_uart.rx_report_pending[index] = true;
  g_uart.rx_used = 0;
  g_uart.rx_errors = 0;
  if (producer_quiesced)
    {
      g_uart.rx_active = false;
    }
}

static void report_worker(void *arg)
{
  struct stm32h7_uart *uart = arg;
  os_uart_backend_tx_progress tx;
  os_uart_backend_rx_progress rx;
  irqstate_t flags;
  bool have_tx;
  uint32_t i;

  for (;;)
    {
      flags = spin_lock_irqsave(&g_uart_hw_lock);
      have_tx = uart->tx_report_pending;
      if (have_tx)
        {
          tx = uart->tx_report;
          uart->tx_report_pending = false;
          uart->tx_reporting++;
        }

      for (i = 0; i < OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL; i++)
        {
          if (uart->rx_report_pending[i])
            {
              rx = uart->rx_reports[i];
              uart->rx_report_pending[i] = false;
              uart->rx_reporting++;
              break;
            }
        }

      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      if (!have_tx && i == OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL)
        {
          return;
        }

      if (have_tx && tx.status.code == OS_OK && tx.uart_tc)
        {
          tx.line_complete_ns = os_typed_now_ns();
          if (tx.line_complete_ns == 0)
            {
              PANIC();
            }

          flags = spin_lock_irqsave(&g_uart_hw_lock);
          if (uart->tx_report.marker == tx.marker)
            {
              uart->tx_report.line_complete_ns = tx.line_complete_ns;
            }

          spin_unlock_irqrestore(&g_uart_hw_lock, flags);
        }

      if (have_tx && os_uart_backend_report_tx(uart->descriptor,
                                               &tx).code != OS_OK)
        {
          PANIC();
        }

      if (i != OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL &&
          os_uart_backend_report_rx(uart->descriptor,
                                    &rx).code != OS_OK)
        {
          PANIC();
        }

      flags = spin_lock_irqsave(&g_uart_hw_lock);
      if (have_tx) uart->tx_reporting--;
      if (i != OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL)
        uart->rx_reporting--;
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
    }
}

/* HAL is initialized only after the Board clock/pin providers have really
 * applied and observed the chosen H723 USART1 resources. */
void HAL_UART_MspInit(UART_HandleTypeDef *hal)
{
  uint64_t kernel_hz;
  g_uart.msp_ready = hal == &g_uart.hal && hal->Instance == DT_ICS_H723_UART_INSTANCE &&
                     ics_h723_uart_clock_observe(&kernel_hz).code == OS_OK &&
                     ics_h723_uart_pins_observed();
}

uint32_t HAL_GetTick(void)
{
  return (uint32_t)TICK2MSEC(clock_systime_ticks());
}

/* Vendor HAL uses oversampling by 16 with DIV1 and accepts BRR 16..65535.
 * A particular requested baud still has to pass HAL's rounded divisor and
 * the actual readback error check in configure(). */
static bool uart_baud_bounds(uint64_t kernel_hz,
                             uint32_t *minimum, uint32_t *maximum)
{
  uint64_t low = (kernel_hz + UINT64_C(65534)) / UINT64_C(65535);
  uint64_t high = kernel_hz / UINT64_C(16);
  if (minimum == NULL || maximum == NULL || low == 0 ||
      low > UINT32_MAX || high > UINT32_MAX || low > high)
    {
      return false;
    }

  *minimum = (uint32_t)low;
  *maximum = (uint32_t)high;
  return true;
}

static os_result describe(void *context, os_uart_capabilities *out)
{
  uint64_t kernel_hz;
  uint32_t minimum;
  uint32_t maximum;
  if (context != &g_uart || out == NULL ||
      out->abi.abi_size < sizeof(*out) || out->abi.abi_major != 1)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  if (ics_h723_uart_clock_observe(&kernel_hz).code != OS_OK ||
      !uart_baud_bounds(kernel_hz, &minimum, &maximum))
    {
      return RESULT(OS_UNAVAILABLE);
    }

  out->flags = 0;
  out->baudrate_min = minimum;
  out->baudrate_max = maximum;
  out->data_bits_mask = 1u << 8;
  out->rx_ring_max_bytes = os_cfg_uart_capacities[0].rx_ring_bytes;
  out->rx_chunk_max_bytes = os_cfg_uart_capacities[0].rx_chunk_bytes;
  out->max_tx_bytes = OS_CFG_UART_COPY_TX_BYTES_TOTAL;
  out->max_requests = OS_CFG_UART_REQUEST_SLOTS_TOTAL;
  out->max_packet_bytes = OS_CFG_UART_PACKET_PAYLOAD_BYTES_TOTAL;
  out->packet_pool_max_count = OS_CFG_UART_PACKET_SLOTS_TOTAL;
  return RESULT(OS_OK);
}

static os_result configure(void *context, const os_uart_config *desired,
                            os_uart_config *actual)
{
  uint64_t kernel_hz;
  uint64_t measured;
  uint64_t difference;
  uint32_t minimum;
  uint32_t maximum;
  irqstate_t flags;
  if (context != &g_uart || desired == NULL || actual == NULL ||
      desired->abi.abi_size < sizeof(*desired) ||
      desired->abi.abi_major != 1 ||
      actual->abi.abi_size < sizeof(*actual) || actual->abi.abi_major != 1 ||
      desired->baudrate == 0 || desired->data_bits != 8 ||
      desired->parity != OS_UART_PARITY_NONE ||
      desired->stop_half_bits != 2 ||
      desired->flow_control != OS_UART_FLOW_NONE ||
      desired->rs485_mode != OS_UART_RS485_OFF ||
      desired->de_assert_ns != 0 || desired->de_release_ns != 0 ||
      desired->rx_idle_us != 0 || desired->reserved != 0)
    {
      return RESULT(OS_UNSUPPORTED);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (g_uart.tx_active || g_uart.rx_active)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (ics_h723_uart_clock_observe(&kernel_hz).code != OS_OK ||
      !ics_h723_uart_pins_observed())
    {
      return RESULT(OS_UNAVAILABLE);
    }

  if (!uart_baud_bounds(kernel_hz, &minimum, &maximum) ||
      desired->baudrate < minimum || desired->baudrate > maximum)
    {
      return RESULT(OS_UNSUPPORTED);
    }

  stm32h7_uart_early_release();
  memset(&g_uart.hal, 0, sizeof(g_uart.hal));
  g_uart.hal.Instance = DT_ICS_H723_UART_INSTANCE;
  g_uart.hal.Init.BaudRate = desired->baudrate;
  g_uart.hal.Init.WordLength = UART_WORDLENGTH_8B;
  g_uart.hal.Init.StopBits = UART_STOPBITS_1;
  g_uart.hal.Init.Parity = UART_PARITY_NONE;
  g_uart.hal.Init.Mode = UART_MODE_TX_RX;
  g_uart.hal.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  g_uart.hal.Init.OverSampling = UART_OVERSAMPLING_16;
  g_uart.hal.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  g_uart.hal.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  g_uart.msp_ready = false;
  if (HAL_UART_Init(&g_uart.hal) != HAL_OK || !g_uart.msp_ready ||
      g_uart.hal.Instance->BRR < 16 ||
      g_uart.hal.Instance->BRR > 65535)
    {
      return RESULT(OS_IO_ERROR);
    }

  measured = (kernel_hz + g_uart.hal.Instance->BRR / 2u) /
             g_uart.hal.Instance->BRR;
  difference = measured > desired->baudrate ?
               measured - desired->baudrate :
               desired->baudrate - measured;
  if (measured == 0 || measured > UINT32_MAX ||
      difference * UINT64_C(50) > desired->baudrate)
    {
      return RESULT(OS_CONFIG_CONFLICT);
    }

  g_uart.actual = *desired;
  g_uart.actual.baudrate = (uint32_t)measured;
  *actual = g_uart.actual;
  g_uart.configured = true;
  return RESULT(OS_OK);
}

static void pio_tx_worker(void *arg)
{
  struct stm32h7_uart *uart = arg;
  irqstate_t flags;
  uint8_t byte;
  uint32_t status = OS_OK;
  for (;;)
    {
      flags = spin_lock_irqsave(&g_uart_hw_lock);
      if (!uart->tx_active || uart->tx.execution != OS_UART_EXEC_PIO)
        {
          spin_unlock_irqrestore(&g_uart_hw_lock, flags);
          return;
        }

      if (uart->tx_stop || uart->tx_queued == uart->tx.length)
        {
          status = uart->tx_stop ? OS_CANCELLED : OS_OK;
          tx_complete_locked(status, true);
          spin_unlock_irqrestore(&g_uart_hw_lock, flags);
          queue_report();
          return;
        }

      byte = uart->tx.pio_tx[uart->tx_queued];
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      if (HAL_UART_Transmit(&uart->hal, &byte, 1, 2) != HAL_OK)
        {
          status = OS_IO_ERROR;
        }

      flags = spin_lock_irqsave(&g_uart_hw_lock);
      if (status == OS_OK)
        {
          uart->tx_queued++;
        }
      else
        {
          tx_complete_locked(status,
              __HAL_UART_GET_FLAG(&g_uart.hal, UART_FLAG_TC) != 0);
        }

      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      if (status != OS_OK)
        {
          queue_report();
          return;
        }
    }
}

static void pio_rx_worker(void *arg)
{
  struct stm32h7_uart *uart = arg;
  irqstate_t flags;
  uint8_t byte = 0;
  HAL_StatusTypeDef hal;
  const os_uart_backend_rx_slot *slot;
  bool done;
  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!uart->rx_active || uart->rx.execution != OS_UART_EXEC_PIO)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return;
    }

  if (uart->rx_stop)
    {
      rx_complete_locked(true);
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      queue_report();
      return;
    }

  slot = &uart->rx.slots[uart->rx_slot_index];
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  hal = HAL_UART_Receive(&uart->hal, &byte, 1, 1);
  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!uart->rx_active || uart->rx.execution != OS_UART_EXEC_PIO)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return;
    }

  if (hal == HAL_OK && uart->rx_used < slot->capacity)
    {
      slot->pio_rx[uart->rx_used++] = byte;
    }
  else if (hal != HAL_TIMEOUT)
    {
      uart->rx_errors |= OS_UART_ERROR_OVERRUN;
      uart->rx_stop = true;
    }

  done = uart->rx_used == slot->capacity || uart->rx_stop;
  if (done)
    {
      rx_complete_locked(true);
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (done)
    {
      queue_report();
    }
  else if (work_queue(HPWORK, &uart->pio_rx_work, pio_rx_worker,
                      uart, 1) < 0)
    {
      PANIC();
    }
}

bool stm32h7_uart_typed_irq_idle(void)
{
  irqstate_t flags = spin_lock_irqsave(&g_uart_hw_lock);
  bool idle = !g_uart.irq_running;
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  return idle;
}

int stm32h7_uart_typed_isr(int irq, void *context, void *arg)
{
  uint32_t isr;
  uint32_t cr1;
  uint32_t errors;
  uint32_t clear = 0;
  irqstate_t flags;
  bool report = false;
  bool dma_quiesce = false;
  (void)context;
  (void)arg;
  if (irq != DT_ICS_H723_UART_IRQ_NUMBER)
    {
      return -EINVAL;
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  g_uart.irq_running = true;
  isr = DT_ICS_H723_UART_INSTANCE->ISR;
  cr1 = DT_ICS_H723_UART_INSTANCE->CR1;
  errors = rx_error_bits(isr);
  if (errors != 0)
    {
      g_uart.rx_errors |= errors;
      if ((isr & USART_ISR_PE) != 0) clear |= USART_ICR_PECF;
      if ((isr & USART_ISR_FE) != 0) clear |= USART_ICR_FECF;
      if ((isr & USART_ISR_NE) != 0) clear |= USART_ICR_NECF;
      if ((isr & USART_ISR_ORE) != 0) clear |= USART_ICR_ORECF;
      __HAL_UART_CLEAR_FLAG(&g_uart.hal, clear);
    }

  if (g_uart.rx_active && g_uart.rx.execution == OS_UART_EXEC_DMA &&
      errors != 0)
    {
      CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAR);
      if (g_rx_dma.active &&
          !g_uart.rx_dma_quiescing)
        {
          dma_stop_stream(&g_rx_dma);
          g_uart.rx_dma_quiescing = true;
          dma_quiesce = true;
        }
    }
  else if (g_uart.rx_active && g_uart.rx.execution == OS_UART_EXEC_IRQ)
    {
      const os_uart_backend_rx_slot *slot =
          &g_uart.rx.slots[g_uart.rx_slot_index];
      if ((isr & USART_ISR_RXNE_RXFNE) != 0 &&
          (cr1 & USART_CR1_RXNEIE) != 0)
        {
          if (g_uart.rx_used < slot->capacity)
            {
              slot->pio_rx[g_uart.rx_used++] =
                  (uint8_t)DT_ICS_H723_UART_INSTANCE->RDR;
            }
          else
            {
              (void)(uint8_t)DT_ICS_H723_UART_INSTANCE->RDR;
              g_uart.rx_errors |= OS_UART_ERROR_OVERRUN;
            }
        }

      if ((isr & USART_ISR_IDLE) != 0)
        {
          __HAL_UART_CLEAR_FLAG(&g_uart.hal, UART_CLEAR_IDLEF);
        }

      if (g_uart.rx_used == slot->capacity ||
          (isr & USART_ISR_IDLE) != 0 && g_uart.rx_used != 0 ||
          g_uart.rx_errors != 0 || g_uart.rx_stop)
        {
          bool final = g_uart.rx_stop || g_uart.rx_errors != 0 ||
                       g_uart.rx_slot_index + 1 == g_uart.rx.slot_count;
          rx_complete_locked(final);
          if (final)
            {
              __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_RXNE);
              __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_IDLE);
              __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_PE);
              __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_ERR);
            }
          else
            {
              g_uart.rx_slot_index++;
            }

          report = true;
        }
    }

  if (g_uart.tx_active && g_uart.tx.execution == OS_UART_EXEC_IRQ &&
      (isr & USART_ISR_TXE_TXFNF) != 0 && (cr1 & USART_CR1_TXEIE) != 0)
    {
      if (!g_uart.tx_stop && g_uart.tx_queued < g_uart.tx.length)
        {
          DT_ICS_H723_UART_INSTANCE->TDR = g_uart.tx.pio_tx[g_uart.tx_queued++];
        }

      if (g_uart.tx_stop || g_uart.tx_queued == g_uart.tx.length)
        {
          __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_TXE);
          __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_TC);
        }
    }

  if (g_uart.tx_active && (isr & USART_ISR_TC) != 0 &&
      (cr1 & USART_CR1_TCIE) != 0)
    {
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_TC);
      __HAL_UART_CLEAR_FLAG(&g_uart.hal, UART_CLEAR_TCF);
      tx_complete_locked(g_uart.tx_stop ? OS_CANCELLED :
                         g_uart.tx_status, true);
      report = true;
    }

  g_uart.irq_running = false;
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (report)
    {
      queue_report();
    }

  if (dma_quiesce)
    {
      queue_dma_rx_quiesce();
    }

  return 0;
}

static int uart_dma_irq(int irq, void *context, void *arg)
{
  struct uart_dma_token *token = arg;
  bool rx = token == &g_rx_dma;
  bool queue = false;
  irqstate_t flags = spin_lock_irqsave(&g_uart_hw_lock);
  token->event = false;
  HAL_DMA_IRQHandler(&token->hal);
  if (token->event && token->active)
    {
      bool error = HAL_DMA_GetError(&token->hal) != HAL_DMA_ERROR_NONE;
      if (rx)
        {
          if (error)
            {
              g_uart.rx_errors |= OS_UART_ERROR_OVERRUN;
            }

          if (!g_uart.rx_dma_quiescing)
            {
              CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAR);
              __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_ERR);
              g_uart.rx_dma_quiescing = true;
              queue = true;
            }
        }
      else
        {
          if (error)
            {
              g_uart.tx_status = OS_IO_ERROR;
            }

          if (!g_uart.tx_dma_quiescing)
            {
              CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAT);
              g_uart.tx_dma_quiescing = true;
              queue = true;
            }
        }

      if (queue)
        {
          dma_stop_stream(token);
        }
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (queue)
    {
      if (rx)
        {
          queue_dma_rx_quiesce();
        }
      else
        {
          queue_dma_tx_quiesce();
        }
    }

  return 0;
}

static void dma_tx_quiesce_worker(void *arg)
{
  struct stm32h7_uart *uart = arg;
  irqstate_t flags;
  size_t residual;
  bool report = false;
  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!uart->tx_active || !uart->tx_dma_quiescing ||
      !g_tx_dma.active)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return;
    }

  if (!dma_settled(&g_tx_dma))
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      queue_dma_tx_quiesce();
      return;
    }

  residual = __HAL_DMA_GET_COUNTER(&g_tx_dma.hal);
  g_tx_dma.active = false;
  uart->tx_dma_quiescing = false;
  if (residual > uart->tx.length)
    {
      uart->tx_status = OS_IO_ERROR;
      uart->tx_dma_consumed = 0;
    }
  else
    {
      uart->tx_dma_consumed = uart->tx.length - residual;
      uart->tx_queued = uart->tx_dma_consumed;
    }

  if (uart->tx_dma_consumed == 0)
    {
      tx_complete_locked(uart->tx_stop ? OS_CANCELLED :
                         uart->tx_status, false);
      report = true;
    }
  else if (__HAL_UART_GET_FLAG(&g_uart.hal, UART_FLAG_TC) != 0)
    {
      __HAL_UART_CLEAR_FLAG(&g_uart.hal, UART_CLEAR_TCF);
      tx_complete_locked(uart->tx_stop ? OS_CANCELLED :
                         uart->tx_status, true);
      report = true;
    }
  else
    {
      __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_TC);
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (report)
    {
      queue_report();
    }
}

static void dma_rx_quiesce_worker(void *arg)
{
  struct stm32h7_uart *uart = arg;
  irqstate_t flags;
  size_t residual;
  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!uart->rx_active || !uart->rx_dma_quiescing ||
      !g_rx_dma.active)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return;
    }

  if (!dma_settled(&g_rx_dma))
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      queue_dma_rx_quiesce();
      return;
    }

  residual = __HAL_DMA_GET_COUNTER(&g_rx_dma.hal);
  g_rx_dma.active = false;
  uart->rx_dma_quiescing = false;
  if (residual > uart->rx.slots[0].capacity)
    {
      uart->rx_used = 0;
      uart->rx_errors |= OS_UART_ERROR_OVERRUN;
    }
  else
    {
      uart->rx_used = uart->rx.slots[0].capacity - residual;
    }

  rx_complete_locked(true);
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  queue_report();
}

static bool tx_dma_plan_matches(const os_uart_backend_tx_plan *plan)
{
  return g_tx_dma.reserved && !g_tx_dma.active &&
         g_tx_dma.epoch != 0 &&
         g_tx_dma.epoch == plan->report_epoch &&
         g_tx_dma.channel_id == plan->dma_channel &&
         plan->dma.path_id == DT_ICS_H723_UART_TX_PATH_ID &&
         plan->dma.master_id == DT_ICS_H723_UART_DMA_MASTER_ID &&
         plan->dma.report_epoch == plan->report_epoch &&
         plan->dma.length >= plan->length &&
         plan->dma.bus_address <= UINT32_MAX &&
         plan->length <= UINT16_MAX;
}

static HAL_StatusTypeDef start_dma(struct uart_dma_token *token, uint32_t src,
                                   uint32_t dst, uint32_t count)
{
  if (HAL_DMA_GetState(&token->hal) == HAL_DMA_STATE_ERROR &&
      HAL_DMA_Init(&token->hal) != HAL_OK)
    {
      return HAL_ERROR;
    }

  HAL_StatusTypeDef status = HAL_DMA_Start_IT(&token->hal, src, dst, count);
  token->active = status == HAL_OK;
  return status;
}

static bool start_tx_dma(const os_uart_backend_tx_plan *plan)
{
  if (start_dma(&g_tx_dma, (uint32_t)plan->dma.bus_address,
                (uint32_t)(uintptr_t)&DT_ICS_H723_UART_INSTANCE->TDR, plan->length) != HAL_OK)
    {
      return false;
    }

  __HAL_UART_CLEAR_FLAG(&g_uart.hal, UART_CLEAR_TCF);
  SET_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAT);
  return true;
}

static bool rx_dma_plan_matches(const os_uart_backend_rx_plan *plan)
{
  const os_uart_backend_rx_slot *slot = &plan->slots[0];
  return g_rx_dma.reserved && !g_rx_dma.active &&
         g_rx_dma.epoch != 0 &&
         g_rx_dma.epoch == plan->report_epoch &&
         g_rx_dma.channel_id == plan->dma_channel &&
         slot->dma.path_id == DT_ICS_H723_UART_RX_PATH_ID &&
         slot->dma.master_id == DT_ICS_H723_UART_DMA_MASTER_ID &&
         slot->dma.report_epoch == plan->report_epoch &&
         slot->dma.length >= slot->capacity &&
         slot->dma.bus_address <= UINT32_MAX &&
         slot->capacity <= UINT16_MAX;
}

static bool start_rx_dma(const os_uart_backend_rx_plan *plan)
{
  const os_uart_backend_rx_slot *slot = &plan->slots[0];
  if (start_dma(&g_rx_dma, (uint32_t)(uintptr_t)&DT_ICS_H723_UART_INSTANCE->RDR,
                (uint32_t)slot->dma.bus_address, slot->capacity) != HAL_OK)
    {
      return false;
    }

  __HAL_UART_CLEAR_FLAG(&g_uart.hal, USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF |
           USART_ICR_PECF);
  SET_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAR);
  __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_ERR);
  return true;
}

static os_result start_tx(void *context,
                           const os_uart_backend_tx_plan *plan)
{
  irqstate_t flags;
  uint64_t kernel_hz;
  if (context != &g_uart || !g_uart.configured || plan == NULL ||
      plan->abi.abi_size < sizeof(*plan) || plan->abi.abi_major != 1 ||
      plan->marker == 0 || plan->length == 0 ||
      plan->report_epoch == 0 ||
      plan->execution > OS_UART_EXEC_DMA)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  if (plan->execution != OS_UART_EXEC_DMA && plan->pio_tx == NULL)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  if (ics_h723_uart_clock_observe(&kernel_hz).code != OS_OK ||
      !ics_h723_uart_pins_observed())
    {
      return RESULT(OS_UNAVAILABLE);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (plan->execution == OS_UART_EXEC_DMA &&
      !tx_dma_plan_matches(plan))
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_CONFIG_CONFLICT);
    }

  if (g_uart.tx_active || g_uart.tx_report_pending || g_uart.tx_reporting)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  g_uart.tx = *plan;
  g_uart.tx_queued = 0;
  g_uart.tx_dma_consumed = 0;
  g_uart.tx_status = OS_OK;
  g_uart.tx_stop = false;
  g_uart.tx_active = true;
  if (plan->execution == OS_UART_EXEC_IRQ)
    {
      __HAL_UART_CLEAR_FLAG(&g_uart.hal, UART_CLEAR_TCF);
      __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_TXE);
    }

  if (plan->execution == OS_UART_EXEC_DMA && !start_tx_dma(plan))
    {
      g_uart.tx_active = false;
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_IO_ERROR);
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (plan->execution == OS_UART_EXEC_PIO &&
      work_queue(HPWORK, &g_uart.pio_tx_work,
                 pio_tx_worker, &g_uart, 0) < 0)
    {
      flags = spin_lock_irqsave(&g_uart_hw_lock);
      g_uart.tx_active = false;
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_IO_ERROR);
    }

  return RESULT(OS_OK);
}

static os_result request_stop_tx(void *context, os_request_id marker)
{
  irqstate_t flags;
  bool report = false;
  bool dma_quiesce = false;
  if (context != &g_uart || marker == 0)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!g_uart.tx_active || g_uart.tx.marker != marker)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_NOT_FOUND);
    }

  g_uart.tx_stop = true;
  if (g_uart.tx.execution == OS_UART_EXEC_IRQ)
    {
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_TXE);
      if (g_uart.tx_queued == 0)
        {
          tx_complete_locked(OS_CANCELLED, false);
          report = true;
        }
      else
        {
          __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_TC);
        }
    }
  else if (g_uart.tx.execution == OS_UART_EXEC_DMA)
    {
      CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAT);
      if (g_tx_dma.active && !g_uart.tx_dma_quiescing)
        {
          dma_stop_stream(&g_tx_dma);
          g_uart.tx_dma_quiescing = true;
          dma_quiesce = true;
        }
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (report)
    {
      queue_report();
    }

  if (dma_quiesce)
    {
      queue_dma_tx_quiesce();
    }

  return RESULT(OS_OK);
}

static os_result query_tx(void *context, os_request_id marker,
                           os_uart_backend_tx_progress *out)
{
  irqstate_t flags;
  if (context != &g_uart || marker == 0 || out == NULL ||
      out->abi.abi_size < sizeof(*out) || out->abi.abi_major != 1)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (g_uart.tx.marker != marker)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_NOT_FOUND);
    }

  if (g_uart.tx_active)
    {
      memset(out, 0, sizeof(*out));
      out->abi.abi_size = sizeof(*out);
      out->abi.abi_major = 1;
      out->marker = marker;
      out->status = RESULT(OS_BUSY);
      out->progress_valid = g_uart.tx.execution != OS_UART_EXEC_DMA;
      out->bytes_on_wire = out->progress_valid ? g_uart.tx_queued : 0;
      out->dma_consumed_bytes = g_uart.tx_dma_consumed;
    }
  else
    {
      *out = g_uart.tx_report;
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  return RESULT(OS_OK);
}

static os_result start_rx(void *context,
                           const os_uart_backend_rx_plan *plan)
{
  irqstate_t flags;
  uint64_t kernel_hz;
  if (context != &g_uart || !g_uart.configured || plan == NULL ||
      plan->abi.abi_size < sizeof(*plan) || plan->abi.abi_major != 1 ||
      plan->producer_marker == 0 || plan->report_epoch == 0 ||
      plan->config_epoch == 0 || plan->slots == NULL ||
      plan->slot_count == 0 ||
      plan->slot_count > OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL ||
      plan->execution > OS_UART_EXEC_DMA)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  for (uint32_t i = 0; i < plan->slot_count; i++)
    {
      if (plan->slots[i].capacity == 0 ||
          (plan->execution != OS_UART_EXEC_DMA &&
           plan->slots[i].pio_rx == NULL))
        {
          return RESULT(OS_INVALID_ARGUMENT);
        }
    }

  if (ics_h723_uart_clock_observe(&kernel_hz).code != OS_OK ||
      !ics_h723_uart_pins_observed())
    {
      return RESULT(OS_UNAVAILABLE);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (plan->execution == OS_UART_EXEC_DMA &&
      !rx_dma_plan_matches(plan))
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_CONFIG_CONFLICT);
    }

  if (g_uart.rx_active || g_uart.rx_reporting)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  g_uart.rx = *plan;
  g_uart.rx_slot_index = 0;
  g_uart.rx_used = 0;
  g_uart.rx_errors = 0;
  g_uart.rx_stop = false;
  g_uart.rx_active = true;
  if (plan->execution == OS_UART_EXEC_IRQ)
    {
      __HAL_UART_CLEAR_FLAG(&g_uart.hal, USART_ICR_IDLECF | USART_ICR_ORECF | USART_ICR_FECF |
               USART_ICR_NECF | USART_ICR_PECF);
      __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_RXNE);
      __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_IDLE);
      __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_PE);
      __HAL_UART_ENABLE_IT(&g_uart.hal, UART_IT_ERR);
    }

  if (plan->execution == OS_UART_EXEC_DMA && !start_rx_dma(plan))
    {
      g_uart.rx_active = false;
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_IO_ERROR);
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (plan->execution == OS_UART_EXEC_PIO &&
      work_queue(HPWORK, &g_uart.pio_rx_work,
                 pio_rx_worker, &g_uart, 0) < 0)
    {
      flags = spin_lock_irqsave(&g_uart_hw_lock);
      g_uart.rx_active = false;
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_IO_ERROR);
    }

  return RESULT(OS_OK);
}

static os_result request_stop_rx(void *context, uint64_t marker)
{
  irqstate_t flags;
  bool dma_quiesce = false;
  if (context != &g_uart || marker == 0)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (!g_uart.rx_active || g_uart.rx.producer_marker != marker)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_NOT_FOUND);
    }

  g_uart.rx_stop = true;
  if (g_uart.rx.execution == OS_UART_EXEC_IRQ)
    {
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_RXNE);
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_IDLE);
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_PE);
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_ERR);
      rx_complete_locked(true);
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      queue_report();
      return RESULT(OS_OK);
    }
  else if (g_uart.rx.execution == OS_UART_EXEC_DMA)
    {
      CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAR);
      __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_ERR);
      if (g_rx_dma.active && !g_uart.rx_dma_quiescing)
        {
          dma_stop_stream(&g_rx_dma);
          g_uart.rx_dma_quiescing = true;
          dma_quiesce = true;
        }
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      if (dma_quiesce)
        {
          queue_dma_rx_quiesce();
        }
      return RESULT(OS_OK);
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  return RESULT(OS_OK);
}

static os_result query_rx(void *context, uint64_t marker,
                           os_uart_backend_rx_progress *out)
{
  irqstate_t flags;
  if (context != &g_uart || marker == 0 || out == NULL ||
      out->abi.abi_size < sizeof(*out) || out->abi.abi_major != 1)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (g_uart.rx.producer_marker != marker)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_NOT_FOUND);
    }

  if (g_uart.rx_active)
    {
      memset(out, 0, sizeof(*out));
      out->abi.abi_size = sizeof(*out);
      out->abi.abi_major = 1;
      out->producer_marker = marker;
      out->slot = g_uart.rx.slots[g_uart.rx_slot_index].slot;
      out->valid_bytes = g_uart.rx_used;
    }
  else
    {
      *out = g_uart.rx_reports[g_uart.rx_slot_index];
    }

  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  return RESULT(OS_OK);
}

static os_result shutdown_uart(void *context)
{
  irqstate_t flags;
  uint32_t i;
  if (context != &g_uart)
    {
      return RESULT(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&g_uart_hw_lock);
  if (g_uart.tx_active || g_uart.rx_active ||
      g_rx_dma.active || g_tx_dma.active ||
      g_uart.tx_dma_quiescing || g_uart.rx_dma_quiescing ||
      g_uart.tx_report_pending || g_uart.tx_reporting ||
      g_uart.rx_reporting)
    {
      spin_unlock_irqrestore(&g_uart_hw_lock, flags);
      return RESULT(OS_BUSY);
    }

  for (i = 0; i < OS_CFG_UART_RX_CHUNK_SLOTS_TOTAL; i++)
    {
      if (g_uart.rx_report_pending[i])
        {
          spin_unlock_irqrestore(&g_uart_hw_lock, flags);
          return RESULT(OS_BUSY);
        }
    }

  __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_TXE);
  __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_TC);
  __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_RXNE);
  __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_IDLE);
  __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_PE);
  __HAL_UART_DISABLE_IT(&g_uart.hal, UART_IT_ERR);
  CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAR);
  CLEAR_BIT(DT_ICS_H723_UART_INSTANCE->CR3, USART_CR3_DMAT);
  g_uart.configured = false;
  spin_unlock_irqrestore(&g_uart_hw_lock, flags);
  if (g_uart.snapshot != NULL)
    {
      const os_platform_snapshot *snapshot = g_uart.snapshot;
      if (os_platform_snapshot_release((os_platform_snapshot *)snapshot).code !=
          OS_OK)
        {
          return RESULT(OS_PARTIAL_FAILURE);
        }

      g_uart.snapshot = NULL;
    }

  return RESULT(OS_OK);
}

static const os_uart_backend_ops g_uart_ops =
{
  .abi = {sizeof(os_uart_backend_ops), 1, 0},
  .describe = describe,
  .configure = configure,
  .start_tx = start_tx,
  .request_stop_tx = request_stop_tx,
  .query_tx = query_tx,
  .start_rx = start_rx,
  .request_stop_rx = request_stop_rx,
  .query_rx = query_rx,
  .shutdown = shutdown_uart
};

os_result stm32h7_uart_typed_backend_register(
    os_descriptor_id descriptor, const os_platform_snapshot *snapshot)
{
  os_result result;
  uint64_t kernel_hz;
  if (descriptor == 0 || snapshot == NULL || g_uart.descriptor != 0 ||
      OS_CFG_UARTS_COUNT != 1 ||
      os_cfg_uart_capacities[0].device_id != DT_ICS_H723_UART_DEVICE_ID ||
      ics_h723_uart_clock_observe(&kernel_hz).code != OS_OK)
    {
      return RESULT(OS_UNAVAILABLE);
    }

  result = os_typed_snapshot_retain(snapshot);
  if (result.code != OS_OK)
    {
      return result;
    }

  g_uart.snapshot = snapshot;
  g_uart.descriptor = descriptor;
  result = os_uart_backend_register(descriptor, &g_uart_ops, &g_uart);
  if (result.code != OS_OK)
    {
      g_uart.descriptor = 0;
      g_uart.snapshot = NULL;
      if (os_platform_snapshot_release((os_platform_snapshot *)snapshot).code !=
          OS_OK)
        {
          return RESULT(OS_PARTIAL_FAILURE);
        }
    }

  return result;
}
