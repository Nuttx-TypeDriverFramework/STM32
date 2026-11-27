/* STM32H7 family HAL/LL DMA & IRQ Typed SPI master bus driver */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/backend/spi.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/driver.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/provider.h>
#include <nuttx/typed/types.h>
#ifdef CONFIG_OS_DMA
#  include <arch/chip/stm32h7_dma.h>
#endif
#include <arch/chip/stm32h7_gpio.h>
#include <arch/chip/stm32h7_irq.h>
#include <arch/chip/stm32h7_spi.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_spi.h"

#define STM32H7_MAX_SPI_PORTS      6u
#define STM32H7_SPI_MAX_TSIZE      32768u
#define SPI_HW_RES(c)              ((os_result){ (c), OS_DOMAIN_SPI, 0u, 0u })

typedef struct stm32h7_spi_dummy_slot
{
  uint8_t tx_fill[STM32H7_DCACHE_LINE_BYTES];
  uint8_t rx_sink[STM32H7_DCACHE_LINE_BYTES];
} stm32h7_spi_dummy_slot;

#ifdef CONFIG_OS_DMA
_Alignas(STM32H7_DCACHE_LINE_BYTES)
static stm32h7_spi_dummy_slot g_spi_dma_dummy[STM32H7_MAX_SPI_PORTS]
    __attribute__((section(".bss.dma_nc_d2_spi")));
#endif

typedef struct stm32h7_spi_port
{
  os_spi_backend                          backend;
  os_irq_listener                         irq_listener;
#ifdef CONFIG_OS_DMA
  stm32h7_dma_listener                    rx_dma_listener;
  stm32h7_dma_listener                    tx_dma_listener;
  os_dma_token                            rx_dma_tok;
  os_dma_token                            tx_dma_tok;
  os_dma_stream                           rx_dma_stream;
  os_dma_stream                           tx_dma_stream;
  os_dma_mapping                          duplex_tx_map;
  os_dma_mapping_info                     rx_dma_seg;
  os_dma_mapping_info                     tx_dma_seg;
  bool                                    rx_stream_open;
  bool                                    tx_stream_open;
  bool                                    rx_dma_done;
  bool                                    tx_dma_done;
#endif
  const os_device_desc                   *dev;
  const struct stm32h7_spi_driver_config *hw_cfg;
  os_spi_bus                             *family_bus;
  SPI_HandleTypeDef                       hal;
  spinlock_t                              lock;
  uint32_t                                slot_index;
  const uint8_t                          *tx_buf;
  uint8_t                                *rx_buf;
  uint32_t                                xfer_len;
  uint32_t                                xfer_done;
  uint32_t                                step_len;
  uint32_t                                irq_tx_idx;
  uint32_t                                irq_rx_idx;
  bool                                    use_dma;
  bool                                    xfer_active;
  bool                                    configured;
  bool                                    in_use;
} stm32h7_spi_port;

static stm32h7_spi_port g_spi_ports[STM32H7_MAX_SPI_PORTS];

static void clear_all_spi_flags(SPI_TypeDef *spix)
{
  LL_SPI_ClearFlag_EOT(spix);
  LL_SPI_ClearFlag_TXTF(spix);
  LL_SPI_ClearFlag_UDR(spix);
  LL_SPI_ClearFlag_OVR(spix);
  LL_SPI_ClearFlag_CRCERR(spix);
  LL_SPI_ClearFlag_MODF(spix);
  LL_SPI_ClearFlag_FRE(spix);
  LL_SPI_ClearFlag_TSER(spix);
  LL_SPI_ClearFlag_SUSP(spix);
}

static void disable_all_spi_irqs(SPI_TypeDef *spix)
{
  LL_SPI_DisableIT_RXP(spix);
  LL_SPI_DisableIT_TXP(spix);
  LL_SPI_DisableIT_DXP(spix);
  LL_SPI_DisableIT_EOT(spix);
  LL_SPI_DisableIT_TXTF(spix);
  LL_SPI_DisableIT_UDR(spix);
  LL_SPI_DisableIT_OVR(spix);
  LL_SPI_DisableIT_FRE(spix);
  LL_SPI_DisableIT_MODF(spix);
}

static uint32_t choose_baud_prescaler(uint32_t kernel_hz,
                                      uint32_t target_hz,
                                      uint32_t *out_actual_hz)
{
  static const struct
  {
    uint32_t div;
    uint32_t hal_mbr;
  } k_table[8] =
  {
    { 2u,   SPI_BAUDRATEPRESCALER_2   },
    { 4u,   SPI_BAUDRATEPRESCALER_4   },
    { 8u,   SPI_BAUDRATEPRESCALER_8   },
    { 16u,  SPI_BAUDRATEPRESCALER_16  },
    { 32u,  SPI_BAUDRATEPRESCALER_32  },
    { 64u,  SPI_BAUDRATEPRESCALER_64  },
    { 128u, SPI_BAUDRATEPRESCALER_128 },
    { 256u, SPI_BAUDRATEPRESCALER_256 }
  };
  uint32_t i;

  for (i = 0u; i < 8u; i++)
    {
      uint32_t actual = kernel_hz / k_table[i].div;
      if (actual <= target_hz || i == 7u)
        {
          if (out_actual_hz != NULL)
            {
              *out_actual_hz = actual;
            }
          return k_table[i].hal_mbr;
        }
    }

  if (out_actual_hz != NULL)
    {
      *out_actual_hz = kernel_hz / 256u;
    }
  return SPI_BAUDRATEPRESCALER_256;
}

#ifdef CONFIG_OS_DMA
static void close_open_dma_streams_locked(stm32h7_spi_port *port)
{
  if (port->duplex_tx_map.v != 0u)
    {
      (void)os_dma_mapping_release(port->duplex_tx_map);
      port->duplex_tx_map = OS_DMA_MAPPING_NONE;
    }

  if (port->tx_stream_open)
    {
      os_dma_stream_close(&port->tx_dma_stream);
      port->tx_stream_open = false;
    }

  if (port->rx_stream_open)
    {
      os_dma_stream_close(&port->rx_dma_stream);
      port->rx_stream_open = false;
    }
}

static os_result launch_next_dma_step_locked(stm32h7_spi_port *port)
{
  SPI_TypeDef *spix = port->hal.Instance;
  uint32_t step = 0u;
  uintptr_t rx_bus_addr;
  uintptr_t tx_bus_addr;
  bool rx_inc;
  bool tx_inc;
  os_result res;

  if (port->rx_stream_open)
    {
      memset(&port->rx_dma_seg, 0, sizeof(port->rx_dma_seg));
      res = os_dma_stream_next(&port->rx_dma_stream, &port->rx_dma_seg);
      if (res.code != OS_OK)
        {
          return res;
        }
      step = port->rx_dma_seg.length;
      rx_bus_addr = port->rx_dma_seg.bus_addr;
      rx_inc = true;

      if (port->tx_buf != NULL)
        {
          memset(&port->tx_dma_seg, 0, sizeof(port->tx_dma_seg));
          res = os_dma_prepare_tx(
              (uint8_t)port->hw_cfg->tx_dma->master_id,
              port->tx_buf + port->xfer_done,
              step,
              1u,
              true,
              &port->duplex_tx_map);
          if (res.code != OS_OK)
            {
              return res;
            }
          res = os_dma_mapping_get_info(port->duplex_tx_map, &port->tx_dma_seg);
          if (res.code != OS_OK)
            {
              (void)os_dma_mapping_release(port->duplex_tx_map);
              port->duplex_tx_map = OS_DMA_MAPPING_NONE;
              return res;
            }
          tx_bus_addr = port->tx_dma_seg.bus_addr;
          tx_inc = true;
        }
      else
        {
          g_spi_dma_dummy[port->slot_index].tx_fill[0] = 0xFFu;
          tx_bus_addr =
              (uintptr_t)&g_spi_dma_dummy[port->slot_index].tx_fill[0];
          tx_inc = false;
        }
    }
  else
    {
      memset(&port->tx_dma_seg, 0, sizeof(port->tx_dma_seg));
      res = os_dma_stream_next(&port->tx_dma_stream, &port->tx_dma_seg);
      if (res.code != OS_OK)
        {
          return res;
        }
      step = port->tx_dma_seg.length;
      tx_bus_addr = port->tx_dma_seg.bus_addr;
      tx_inc = true;
      rx_bus_addr = (uintptr_t)&g_spi_dma_dummy[port->slot_index].rx_sink[0];
      rx_inc = false;
    }

  if (step == 0u)
    {
      return SPI_HW_RES(OS_IO_ERROR);
    }

  port->step_len = step;
  port->rx_dma_done = false;
  port->tx_dma_done = false;

  /* RM0468 §52.4.12 exact order: SPE=0 -> RXDMAEN & RX stream -> TX stream &
   * TXDMAEN -> TSIZE -> SPE=1 -> CSTART=1.
   */
  LL_SPI_Disable(spix);
  LL_SPI_DisableDMAReq_TX(spix);
  LL_SPI_DisableDMAReq_RX(spix);
  disable_all_spi_irqs(spix);
  clear_all_spi_flags(spix);

  LL_SPI_EnableDMAReq_RX(spix);
  res = stm32h7_dma_start_oneshot(
      &port->rx_dma_tok,
      false,
      rx_inc,
      (uintptr_t)LL_SPI_DMA_GetRxRegAddr(spix),
      rx_bus_addr,
      step,
      &port->rx_dma_listener);
  if (res.code != OS_OK)
    {
      LL_SPI_DisableDMAReq_RX(spix);
      return res;
    }

  res = stm32h7_dma_start_oneshot(
      &port->tx_dma_tok,
      true,
      tx_inc,
      (uintptr_t)LL_SPI_DMA_GetTxRegAddr(spix),
      tx_bus_addr,
      step,
      &port->tx_dma_listener);
  if (res.code != OS_OK)
    {
      (void)stm32h7_dma_stop_sync(&port->rx_dma_tok, step);
      LL_SPI_DisableDMAReq_RX(spix);
      return res;
    }

  LL_SPI_EnableDMAReq_TX(spix);
  LL_SPI_SetTransferSize(spix, step);
  LL_SPI_Enable(spix);
  LL_SPI_StartMasterTransfer(spix);
  return OS_RESULT_OK;
}

static void handle_dma_step_progress(stm32h7_spi_port *port,
                                     bool is_rx,
                                     uint32_t events)
{
  SPI_TypeDef *spix = port->hal.Instance;
  os_result finish_status = OS_RESULT_OK;
  bool notify_bus = false;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->xfer_active || !port->use_dma)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  if ((events & STM32H7_DMA_EV_ERROR) != 0u)
    {
      LL_SPI_DisableDMAReq_TX(spix);
      LL_SPI_DisableDMAReq_RX(spix);
      (void)stm32h7_dma_stop_sync(&port->tx_dma_tok, port->step_len);
      (void)stm32h7_dma_stop_sync(&port->rx_dma_tok, port->step_len);
      LL_SPI_Disable(spix);
      clear_all_spi_flags(spix);
      close_open_dma_streams_locked(port);
      port->xfer_active = false;
      finish_status = SPI_HW_RES(OS_IO_ERROR);
      notify_bus = true;
      spin_unlock_irqrestore(&port->lock, flags);

      if (notify_bus && port->family_bus != NULL)
        {
          os_spi_backend_transfer_done(port->family_bus, finish_status);
        }
      return;
    }

  if ((events & STM32H7_DMA_EV_TC) == 0u)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  if (is_rx)
    {
      port->rx_dma_done = true;
    }
  else
    {
      port->tx_dma_done = true;
    }

  if (!port->rx_dma_done || !port->tx_dma_done)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  LL_SPI_DisableDMAReq_TX(spix);
  LL_SPI_DisableDMAReq_RX(spix);
  LL_SPI_Disable(spix);
  clear_all_spi_flags(spix);

  if (port->duplex_tx_map.v != 0u)
    {
      finish_status = os_dma_mapping_complete(
          port->duplex_tx_map, port->step_len, true);
      (void)os_dma_mapping_release(port->duplex_tx_map);
      port->duplex_tx_map = OS_DMA_MAPPING_NONE;
    }
  else if (port->tx_stream_open)
    {
      finish_status = os_dma_stream_complete_step(
          &port->tx_dma_stream, port->step_len, true);
    }

  if (finish_status.code == OS_OK && port->rx_stream_open)
    {
      finish_status = os_dma_stream_complete_step(
          &port->rx_dma_stream, port->step_len, true);
    }

  port->xfer_done += port->step_len;

  if (finish_status.code != OS_OK)
    {
      close_open_dma_streams_locked(port);
      port->xfer_active = false;
      notify_bus = true;
    }
  else if (port->xfer_done < port->xfer_len)
    {
      finish_status = launch_next_dma_step_locked(port);
      if (finish_status.code != OS_OK)
        {
          close_open_dma_streams_locked(port);
          port->xfer_active = false;
          notify_bus = true;
        }
    }
  else
    {
      close_open_dma_streams_locked(port);
      port->xfer_active = false;
      finish_status = OS_RESULT_OK;
      notify_bus = true;
    }

  spin_unlock_irqrestore(&port->lock, flags);

  if (notify_bus && port->family_bus != NULL)
    {
      os_spi_backend_transfer_done(port->family_bus, finish_status);
    }
}

static void on_spi_rx_dma_event(stm32h7_dma_listener *self, uint32_t events)
{
  stm32h7_spi_port *port =
      OS_CONTAINER_OF(self, stm32h7_spi_port, rx_dma_listener);
  handle_dma_step_progress(port, true, events);
}

static void on_spi_tx_dma_event(stm32h7_dma_listener *self, uint32_t events)
{
  stm32h7_spi_port *port =
      OS_CONTAINER_OF(self, stm32h7_spi_port, tx_dma_listener);
  handle_dma_step_progress(port, false, events);
}
#endif /* CONFIG_OS_DMA */

static void start_next_irq_chunk_locked(stm32h7_spi_port *port)
{
  SPI_TypeDef *spix = port->hal.Instance;
  uint32_t rem = port->xfer_len - port->irq_rx_idx;
  uint32_t chunk = rem > STM32H7_SPI_MAX_TSIZE ? STM32H7_SPI_MAX_TSIZE : rem;
  uint32_t primed = 0u;

  port->step_len = chunk;

  LL_SPI_Disable(spix);
  disable_all_spi_irqs(spix);
  clear_all_spi_flags(spix);
  LL_SPI_SetTransferSize(spix, chunk);
  LL_SPI_Enable(spix);

  while (primed < chunk && primed < 8u && LL_SPI_IsActiveFlag_TXP(spix))
    {
      uint8_t b = port->tx_buf != NULL ? port->tx_buf[port->irq_tx_idx] : 0xFFu;
      LL_SPI_TransmitData8(spix, b);
      port->irq_tx_idx++;
      primed++;
    }

  LL_SPI_EnableIT_RXP(spix);
  if (port->irq_tx_idx < (port->irq_rx_idx + chunk))
    {
      LL_SPI_EnableIT_TXP(spix);
    }
  LL_SPI_EnableIT_EOT(spix);
  LL_SPI_EnableIT_OVR(spix);
  LL_SPI_EnableIT_UDR(spix);
  LL_SPI_EnableIT_FRE(spix);
  LL_SPI_EnableIT_MODF(spix);
  LL_SPI_StartMasterTransfer(spix);
}

static void stm32h7_spi_irq_handler(os_irq_listener *self)
{
  stm32h7_spi_port *port =
      OS_CONTAINER_OF(self, stm32h7_spi_port, irq_listener);
  SPI_TypeDef *spix = port->hal.Instance;
  os_result finish_status = OS_RESULT_OK;
  bool notify_bus = false;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->xfer_active || port->use_dma)
    {
      disable_all_spi_irqs(spix);
      clear_all_spi_flags(spix);
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  if (LL_SPI_IsActiveFlag_OVR(spix) ||
      LL_SPI_IsActiveFlag_UDR(spix) ||
      LL_SPI_IsActiveFlag_FRE(spix) ||
      LL_SPI_IsActiveFlag_MODF(spix))
    {
      disable_all_spi_irqs(spix);
      LL_SPI_Disable(spix);
      clear_all_spi_flags(spix);
      port->xfer_active = false;
      finish_status = SPI_HW_RES(OS_IO_ERROR);
      notify_bus = true;
      spin_unlock_irqrestore(&port->lock, flags);

      if (notify_bus && port->family_bus != NULL)
        {
          os_spi_backend_transfer_done(port->family_bus, finish_status);
        }
      return;
    }

  while (LL_SPI_IsActiveFlag_RXP(spix) && port->irq_rx_idx < port->xfer_len)
    {
      uint8_t rx_byte = LL_SPI_ReceiveData8(spix);
      if (port->rx_buf != NULL)
        {
          port->rx_buf[port->irq_rx_idx] = rx_byte;
        }
      port->irq_rx_idx++;
    }

  uint32_t chunk_target = port->xfer_done + port->step_len;
  while (port->irq_tx_idx < chunk_target &&
         (port->irq_tx_idx - port->irq_rx_idx) < 8u &&
         LL_SPI_IsActiveFlag_TXP(spix))
    {
      uint8_t tx_byte =
          port->tx_buf != NULL ? port->tx_buf[port->irq_tx_idx] : 0xFFu;
      LL_SPI_TransmitData8(spix, tx_byte);
      port->irq_tx_idx++;
    }

  if (port->irq_tx_idx >= chunk_target)
    {
      LL_SPI_DisableIT_TXP(spix);
    }

  if (port->irq_rx_idx >= chunk_target && LL_SPI_IsActiveFlag_EOT(spix))
    {
      disable_all_spi_irqs(spix);
      LL_SPI_Disable(spix);
      clear_all_spi_flags(spix);
      port->xfer_done = port->irq_rx_idx;

      if (port->xfer_done < port->xfer_len)
        {
          start_next_irq_chunk_locked(port);
        }
      else
        {
          port->xfer_active = false;
          finish_status = OS_RESULT_OK;
          notify_bus = true;
        }
    }

  spin_unlock_irqrestore(&port->lock, flags);

  if (notify_bus && port->family_bus != NULL)
    {
      os_spi_backend_transfer_done(port->family_bus, finish_status);
    }
}

static os_result stm32h7_spi_configure(os_spi_backend *hw,
                                       const os_spi_slave_config *slave,
                                       uint32_t *out_actual_hz)
{
  stm32h7_spi_port *port = OS_CONTAINER_OF(hw, stm32h7_spi_port, backend);
  const os_spi_family_config_t *fam_cfg;
  uint32_t kernel_hz;
  uint32_t target_hz;
  uint32_t actual_hz = 0u;
  uint32_t mbr;

  if (slave == NULL)
    {
      return SPI_HW_RES(OS_INVALID_ARGUMENT);
    }

  if (slave->bits_per_word != 8u)
    {
      return SPI_HW_RES(OS_UNSUPPORTED);
    }

  fam_cfg = (const os_spi_family_config_t *)(uintptr_t)port->dev->family_config;
  target_hz = slave->max_hz;
  if (fam_cfg != NULL && fam_cfg->max_hz != 0u && target_hz > fam_cfg->max_hz)
    {
      target_hz = fam_cfg->max_hz;
    }

  kernel_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  if (kernel_hz == 0u)
    {
      return SPI_HW_RES(OS_UNAVAILABLE);
    }

  mbr = choose_baud_prescaler(kernel_hz, target_hz, &actual_hz);

  LL_SPI_Disable(port->hal.Instance);
  disable_all_spi_irqs(port->hal.Instance);
  clear_all_spi_flags(port->hal.Instance);

  memset(&port->hal, 0, sizeof(port->hal));
  port->hal.Instance = port->hw_cfg->instance;
  port->hal.Init.Mode = SPI_MODE_MASTER;
  port->hal.Init.Direction = SPI_DIRECTION_2LINES;
  port->hal.Init.DataSize = SPI_DATASIZE_8BIT;
  port->hal.Init.CLKPolarity =
      (slave->mode == OS_SPI_MODE_2 || slave->mode == OS_SPI_MODE_3) ?
      SPI_POLARITY_HIGH : SPI_POLARITY_LOW;
  port->hal.Init.CLKPhase =
      (slave->mode == OS_SPI_MODE_1 || slave->mode == OS_SPI_MODE_3) ?
      SPI_PHASE_2EDGE : SPI_PHASE_1EDGE;
  port->hal.Init.NSS = SPI_NSS_SOFT;
  port->hal.Init.BaudRatePrescaler = mbr;
  port->hal.Init.FirstBit =
      slave->lsb_first ? SPI_FIRSTBIT_LSB : SPI_FIRSTBIT_MSB;
  port->hal.Init.TIMode = SPI_TIMODE_DISABLE;
  port->hal.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  port->hal.Init.CRCPolynomial = 7u;
  port->hal.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  port->hal.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  port->hal.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  port->hal.Init.TxCRCInitializationPattern =
      SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  port->hal.Init.RxCRCInitializationPattern =
      SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  port->hal.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  port->hal.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  port->hal.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  port->hal.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_ENABLE;
  port->hal.Init.IOSwap = SPI_IO_SWAP_DISABLE;

  if (HAL_SPI_Init(&port->hal) != HAL_OK)
    {
      return SPI_HW_RES(OS_IO_ERROR);
    }

  LL_SPI_Disable(port->hal.Instance);
  LL_SPI_SetFIFOThreshold(port->hal.Instance, LL_SPI_FIFO_TH_01DATA);
  clear_all_spi_flags(port->hal.Instance);

#ifdef CONFIG_OS_DMA
  if (port->use_dma)
    {
      os_result res = os_device_dma_token(port->dev, 0u, &port->rx_dma_tok);
      if (res.code != OS_OK)
        {
          return res;
        }
      res = os_device_dma_token(port->dev, 1u, &port->tx_dma_tok);
      if (res.code != OS_OK)
        {
          return res;
        }
    }
#endif

  port->configured = true;
  if (out_actual_hz != NULL)
    {
      *out_actual_hz = actual_hz;
    }

  return OS_RESULT_OK;
}

static os_result stm32h7_spi_set_cs(os_spi_backend *hw,
                                    uint32_t cs_id,
                                    bool active)
{
  uint32_t port_index;
  uint32_t line;
  bool active_high;

  (void)hw;
  if (cs_id == OS_SPI_CS_NONE)
    {
      return OS_RESULT_OK;
    }

  port_index = (cs_id >> 8) & 0xFFu;
  line = cs_id & 0xFFu;
  active_high = (cs_id & 0x10000u) != 0u;

  return stm32h7_gpio_write_claimed_pin(
      port_index, line, (active == active_high));
}

static os_result stm32h7_spi_transfer_start(os_spi_backend *hw,
                                            const uint8_t *tx_buf,
                                            uint8_t *rx_buf,
                                            uint32_t len)
{
  stm32h7_spi_port *port = OS_CONTAINER_OF(hw, stm32h7_spi_port, backend);
  irqstate_t flags;

  if (!port->configured || len == 0u || (tx_buf == NULL && rx_buf == NULL))
    {
      return SPI_HW_RES(OS_INVALID_ARGUMENT);
    }

#ifdef CONFIG_OS_DMA
  if (port->use_dma)
    {
      os_dma_stream rx_stream;
      os_dma_stream tx_stream;
      bool have_rx = (rx_buf != NULL);
      bool have_tx = (tx_buf != NULL);
      os_result res;

      memset(&rx_stream, 0, sizeof(rx_stream));
      memset(&tx_stream, 0, sizeof(tx_stream));

      if (have_rx)
        {
          uint32_t max_rx_step = STM32H7_SPI_MAX_TSIZE;
          if (have_tx)
            {
              uint32_t tx_blk = os_dma_max_bounce_block(
                  (uint8_t)port->hw_cfg->tx_dma->master_id);
              if (tx_blk > 0u && tx_blk < max_rx_step)
                {
                  max_rx_step = tx_blk;
                }
            }
          res = os_dma_stream_init_rx(
              &rx_stream,
              (uint8_t)port->hw_cfg->rx_dma->master_id,
              rx_buf,
              len,
              1u,
              max_rx_step,
              true);
          if (res.code != OS_OK)
            {
              return res;
            }
        }
      else
        {
          res = os_dma_stream_init_tx(
              &tx_stream,
              (uint8_t)port->hw_cfg->tx_dma->master_id,
              tx_buf,
              len,
              1u,
              STM32H7_SPI_MAX_TSIZE,
              true);
          if (res.code != OS_OK)
            {
              return res;
            }
        }

      flags = spin_lock_irqsave(&port->lock);
      if (port->xfer_active)
        {
          spin_unlock_irqrestore(&port->lock, flags);
          if (!have_rx && have_tx)
            {
              os_dma_stream_close(&tx_stream);
            }
          if (have_rx)
            {
              os_dma_stream_close(&rx_stream);
            }
          return SPI_HW_RES(OS_BUSY);
        }

      port->tx_buf = tx_buf;
      port->rx_buf = rx_buf;
      port->xfer_len = len;
      port->xfer_done = 0u;
      port->rx_dma_stream = rx_stream;
      port->tx_dma_stream = tx_stream;
      port->duplex_tx_map = OS_DMA_MAPPING_NONE;
      port->rx_stream_open = have_rx;
      port->tx_stream_open = (!have_rx && have_tx);
      port->xfer_active = true;

      res = launch_next_dma_step_locked(port);
      if (res.code != OS_OK)
        {
          close_open_dma_streams_locked(port);
          port->xfer_active = false;
          spin_unlock_irqrestore(&port->lock, flags);
          return res;
        }

      spin_unlock_irqrestore(&port->lock, flags);
      return OS_RESULT_OK;
    }
#endif /* CONFIG_OS_DMA */

  flags = spin_lock_irqsave(&port->lock);
  if (port->xfer_active)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return SPI_HW_RES(OS_BUSY);
    }

  port->tx_buf = tx_buf;
  port->rx_buf = rx_buf;
  port->xfer_len = len;
  port->xfer_done = 0u;
  port->irq_tx_idx = 0u;
  port->irq_rx_idx = 0u;
  port->xfer_active = true;

  start_next_irq_chunk_locked(port);
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

static void stm32h7_spi_transfer_stop(os_spi_backend *hw)
{
  stm32h7_spi_port *port = OS_CONTAINER_OF(hw, stm32h7_spi_port, backend);
  SPI_TypeDef *spix = port->hal.Instance;
  irqstate_t flags;

  flags = spin_lock_irqsave(&port->lock);
  if (!port->xfer_active)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return;
    }

  disable_all_spi_irqs(spix);
#ifdef CONFIG_OS_DMA
  if (port->use_dma)
    {
      LL_SPI_DisableDMAReq_TX(spix);
      LL_SPI_DisableDMAReq_RX(spix);
      (void)stm32h7_dma_stop_sync(&port->tx_dma_tok, port->step_len);
      (void)stm32h7_dma_stop_sync(&port->rx_dma_tok, port->step_len);
      close_open_dma_streams_locked(port);
    }
#endif
  LL_SPI_Disable(spix);
  clear_all_spi_flags(spix);
  port->xfer_active = false;
  spin_unlock_irqrestore(&port->lock, flags);
}

static os_result stm32h7_spi_shutdown(os_spi_backend *hw)
{
  stm32h7_spi_port *port = OS_CONTAINER_OF(hw, stm32h7_spi_port, backend);

  stm32h7_spi_transfer_stop(hw);
  if (port->configured)
    {
      (void)HAL_SPI_DeInit(&port->hal);
      port->configured = false;
    }

  return OS_RESULT_OK;
}

static const os_spi_backend_ops g_stm32h7_spi_ops =
{
  .configure      = stm32h7_spi_configure,
  .set_cs         = stm32h7_spi_set_cs,
  .transfer_start = stm32h7_spi_transfer_start,
  .transfer_stop  = stm32h7_spi_transfer_stop,
  .shutdown       = stm32h7_spi_shutdown
};

static os_result stm32h7_spi_probe(
    const os_device_desc *dev,
    const struct stm32h7_spi_driver_config *cfg)
{
  const os_spi_family_config_t *fam_cfg;
  os_spi_slave_config init_slave;
  stm32h7_spi_port *port = NULL;
  os_result res;
  uint32_t i;

  if (dev == NULL || cfg == NULL || cfg->instance == NULL)
    {
      return SPI_HW_RES(OS_INVALID_ARGUMENT);
    }

  fam_cfg = (const os_spi_family_config_t *)(uintptr_t)dev->family_config;
  if (fam_cfg == NULL)
    {
      return SPI_HW_RES(OS_CONFIG_CONFLICT);
    }

  for (i = 0u; i < STM32H7_MAX_SPI_PORTS; i++)
    {
      if (g_spi_ports[i].in_use &&
          g_spi_ports[i].hw_cfg != NULL &&
          g_spi_ports[i].hw_cfg->instance == cfg->instance)
        {
          port = &g_spi_ports[i];
          break;
        }
    }

  if (port == NULL)
    {
      for (i = 0u; i < STM32H7_MAX_SPI_PORTS; i++)
        {
          if (!g_spi_ports[i].in_use)
            {
              port = &g_spi_ports[i];
              break;
            }
        }
    }

  if (port == NULL)
    {
      return SPI_HW_RES(OS_NO_MEMORY);
    }

  memset(port, 0, sizeof(*port));
  for (i = 0u; i < STM32H7_MAX_SPI_PORTS; i++)
    {
      if (&g_spi_ports[i] == port)
        {
          port->slot_index = i;
          break;
        }
    }

  port->in_use = true;
  port->dev = dev;
  port->hw_cfg = cfg;
  port->backend.ops = &g_stm32h7_spi_ops;
  port->irq_listener.on_irq = stm32h7_spi_irq_handler;
  spin_lock_init(&port->lock);

#ifdef CONFIG_OS_DMA
  port->rx_dma_listener.on_dma_event = on_spi_rx_dma_event;
  port->tx_dma_listener.on_dma_event = on_spi_tx_dma_event;
  if (fam_cfg->use_dma)
    {
      if (cfg->rx_dma == NULL || cfg->tx_dma == NULL)
        {
          memset(port, 0, sizeof(*port));
          return SPI_HW_RES(OS_CONFIG_CONFLICT);
        }
      port->use_dma = true;
    }
#else
  if (fam_cfg->use_dma)
    {
      memset(port, 0, sizeof(*port));
      return SPI_HW_RES(OS_UNSUPPORTED);
    }
#endif

  res = os_device_irq_attach(dev, 0u, &port->irq_listener);
  if (res.code != OS_OK)
    {
      memset(port, 0, sizeof(*port));
      return res;
    }

  memset(&init_slave, 0, sizeof(init_slave));
  init_slave.cs_id = OS_SPI_CS_NONE;
  init_slave.max_hz = fam_cfg->max_hz;
  init_slave.mode = OS_SPI_MODE_0;
  init_slave.bits_per_word = 8u;
  init_slave.lsb_first = false;

  res = stm32h7_spi_configure(&port->backend, &init_slave, NULL);
  if (res.code != OS_OK)
    {
      /* H9: roll back IRQ attach on probe failure */
      stm32h7_irq_detach(cfg->irqn);
      memset(port, 0, sizeof(*port));
      return res;
    }

  port->family_bus = os_spi_backend_register(dev, &port->backend);
  if (port->family_bus == NULL)
    {
      (void)HAL_SPI_DeInit(&port->hal);
      stm32h7_irq_detach(cfg->irqn);
      memset(port, 0, sizeof(*port));
      return SPI_HW_RES(OS_CONFIG_CONFLICT);
    }

  return OS_RESULT_OK;
}

OS_DRIVER(stm32h7_spi_driver,
          struct stm32h7_spi_driver_config,
          stm32h7_spi_probe);
