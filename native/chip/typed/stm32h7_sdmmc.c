/* STM32H7 family LL/IDMA three-tier (Poll / Irq / Dma) Typed SDMMC host controller driver */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/semaphore.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/backend/block.h>
#include <nuttx/typed/backend/sdmmc.h>
#include <nuttx/typed/backend/sync.h>
#include <nuttx/typed/driver.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/provider.h>
#include <nuttx/typed/types.h>
#include <arch/chip/stm32h7_gpio.h>
#include <arch/chip/stm32h7_irq.h>
#include <arch/chip/stm32h7_sdmmc.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_sdmmc.h>

#define STM32H7_MAX_SDMMC_PORTS       2u
#define STM32H7_SDMMC_MAX_KER_HZ      200000000u
#define STM32H7_SDMMC_IDENT_MAX_HZ    400000u
#define STM32H7_SDMMC_MAX_CLKDIV      0x3FFu
#define STM32H7_SDMMC_POWERUP_US      2500u

/* [ARCH-B2-3] Sector-aligned 25-bit DLEN ceiling: 65535u * 512u (never 0x01FFFF00u) */
#define STM32H7_SDMMC_MAX_DATA_BYTES  0x01FFFE00u

/* RM0468 §55.9.13 bit 27: IDMA transfer error interrupt enable omitted by CMSIS */
#define STM32H7_SDMMC_IT_IDMATE       SDMMC_STA_IDMATE

/* Command completion flags cleared AFTER response — excludes SDMMC_FLAG_BUSYD0END ([D-12]) */
#define STM32H7_SDMMC_CMD_DONE_FLAGS \
  (SDMMC_FLAG_CCRCFAIL | SDMMC_FLAG_CTIMEOUT | SDMMC_FLAG_CMDREND | \
   SDMMC_FLAG_CMDSENT  | SDMMC_FLAG_DABORT)

#define STM32H7_SDMMC_DATA_ERR_FLAGS \
  (SDMMC_FLAG_DCRCFAIL | SDMMC_FLAG_DTIMEOUT | SDMMC_FLAG_RXOVERR | \
   SDMMC_FLAG_TXUNDERR | SDMMC_FLAG_IDMATE)

#define STM32H7_SDMMC_ALL_XFER_IT \
  (SDMMC_IT_DCRCFAIL | SDMMC_IT_DTIMEOUT | SDMMC_IT_RXOVERR | \
   SDMMC_IT_TXUNDERR | SDMMC_IT_DATAEND  | SDMMC_IT_RXFIFOHF | \
   SDMMC_IT_TXFIFOHE | SDMMC_IT_IDMABTC  | SDMMC_IT_BUSYD0END | \
   STM32H7_SDMMC_IT_IDMATE)

#define SDMMC_HW_RES(c)               ((os_result){ (c), OS_DOMAIN_STORAGE, 0u, 0u })
#define SDMMC_HW_RES_DET(c, det)      ((os_result){ (c), OS_DOMAIN_STORAGE, 0u, (det) })

_Static_assert(STM32H7_SDMMC_MAX_DATA_BYTES == 65535u * OS_SDMMC_SECTOR_BYTES,
               "STM32H7_SDMMC_MAX_DATA_BYTES must equal 65535 * 512");
_Static_assert(STM32H7_SDMMC_MAX_DATA_BYTES <= SDMMC_MAX_DATA_LENGTH,
               "STM32H7_SDMMC_MAX_DATA_BYTES must fit 25-bit SDMMC DLEN");
_Static_assert(STM32H7_SDMMC_IT_IDMATE == 0x08000000UL,
               "STM32H7_SDMMC_IT_IDMATE must be bit 27");

typedef struct stm32h7_sdmmc_port
{
  os_sdmmc_slot                             slot;
  os_sdmmc_hc_backend                       hc;
  os_irq_listener                           irq_listener;
  const os_device_desc                     *dev;
  const struct stm32h7_sdmmc_driver_config *hw_cfg;
  SDMMC_TypeDef                            *sdmmcx;
  spinlock_t                                lock;
  sem_t                                     busy_sem;
  const uint8_t                            *tx_buf;
  uint8_t                                  *rx_buf;
  uint32_t                                  xfer_len;
  uint32_t                                  xfer_offset;
  uint32_t                                  bus_hz;
  IRQn_Type                                 attached_irqn;
  uint8_t                                   transport_mode;
  uint8_t                                   cmd_line;
  uint8_t                                   cd_line;
  uint8_t                                   wp_line;
  bool                                      active_is_dma;
  bool                                      xfer_active;
  bool                                      waiting_busy;
  bool                                      busy_done;
  bool                                      bus_acquired;
  bool                                      irq_attached;
  bool                                      busy_sem_inited;
  bool                                      in_use;
} stm32h7_sdmmc_port;

static stm32h7_sdmmc_port g_sdmmc_ports[STM32H7_MAX_SDMMC_PORTS];

static inline bool deadline_expired(os_deadline deadline)
{
  if (deadline.monotonic_ns == 0u)
    {
      return true;
    }

  if (deadline.monotonic_ns == UINT64_MAX)
    {
      return false;
    }

  return os_typed_now_ns() >= deadline.monotonic_ns;
}

static bool extract_pin_line(const stm32h7_pin_hw_entry *entry, uint8_t *out_line)
{
  uint32_t line;

  if (entry == NULL || entry->port == NULL || entry->pin_mask == 0u)
    {
      return false;
    }

  line = entry->pin_id & 0x0Fu;
  if (((entry->pin_id >> 4u) != entry->port_index) ||
      entry->pin_mask != (UINT32_C(1) << line))
    {
      return false;
    }

  if (out_line != NULL)
    {
      *out_line = (uint8_t)line;
    }

  return true;
}

/* Silicon Law 6 & [B4-4]: Atomic CMD=0u halt, FIFORST->0u reset, & flag clear */
static void abort_halt_hw_locked(SDMMC_TypeDef *sdmmcx)
{
  __SDMMC_DISABLE_IT(sdmmcx, STM32H7_SDMMC_ALL_XFER_IT);
  WRITE_REG(sdmmcx->CMD, 0u);
  WRITE_REG(sdmmcx->IDMACTRL, SDMMC_DISABLE_IDMA);
  WRITE_REG(sdmmcx->DCTRL, SDMMC_DCTRL_FIFORST);
  WRITE_REG(sdmmcx->DCTRL, 0u);
  WRITE_REG(sdmmcx->DLEN, 0u);
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_FLAGS);
}

/* Silicon Law 1: Ceiling CLKDIV computation (prevents ST HAL truncation overclock) */
static os_result compute_clkdiv(uint32_t kernel_hz,
                                uint32_t target_hz,
                                uint32_t *out_clkdiv,
                                uint32_t *out_actual_hz)
{
  uint32_t clkdiv;
  uint32_t actual_hz;

  if (kernel_hz == 0u || target_hz == 0u)
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

  if (target_hz >= kernel_hz)
    {
      clkdiv = 0u;
      actual_hz = kernel_hz;
    }
  else
    {
      uint64_t denom = 2ULL * (uint64_t)target_hz;
      uint64_t div = ((uint64_t)kernel_hz + denom - 1ULL) / denom;

      if (div == 0ULL)
        {
          div = 1ULL;
        }
      if (div > (uint64_t)STM32H7_SDMMC_MAX_CLKDIV)
        {
          div = (uint64_t)STM32H7_SDMMC_MAX_CLKDIV;
        }

      clkdiv = (uint32_t)div;
      actual_hz = kernel_hz / (2u * clkdiv);
    }

  if (out_clkdiv != NULL)
    {
      *out_clkdiv = clkdiv;
    }
  if (out_actual_hz != NULL)
    {
      *out_actual_hz = actual_hz;
    }

  return OS_RESULT_OK;
}

static bool map_bus_wide(os_sdmmc_bus_width width, uint32_t *out_wide)
{
  switch (width)
    {
      case OS_SDMMC_BUS_WIDTH_1B:
        *out_wide = SDMMC_BUS_WIDE_1B;
        return true;
      case OS_SDMMC_BUS_WIDTH_4B:
        *out_wide = SDMMC_BUS_WIDE_4B;
        return true;
      case OS_SDMMC_BUS_WIDTH_8B:
        *out_wide = SDMMC_BUS_WIDE_8B;
        return true;
      default:
        return false;
    }
}

static bool map_block_size(uint8_t block_size_log2, uint32_t *out_dblocksize)
{
  switch (block_size_log2)
    {
      case 0u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_1B;     return true;
      case 1u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_2B;     return true;
      case 2u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_4B;     return true;
      case 3u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_8B;     return true;
      case 4u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_16B;    return true;
      case 5u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_32B;    return true;
      case 6u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_64B;    return true;
      case 7u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_128B;   return true;
      case 8u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_256B;   return true;
      case 9u:  *out_dblocksize = SDMMC_DATABLOCK_SIZE_512B;   return true;
      case 10u: *out_dblocksize = SDMMC_DATABLOCK_SIZE_1024B;  return true;
      case 11u: *out_dblocksize = SDMMC_DATABLOCK_SIZE_2048B;  return true;
      case 12u: *out_dblocksize = SDMMC_DATABLOCK_SIZE_4096B;  return true;
      case 13u: *out_dblocksize = SDMMC_DATABLOCK_SIZE_8192B;  return true;
      case 14u: *out_dblocksize = SDMMC_DATABLOCK_SIZE_16384B; return true;
      default:  return false;
    }
}

static uint32_t compute_dtimer_cycles(uint32_t bus_hz, uint32_t timeout_ms)
{
  uint32_t eff_hz = bus_hz > 0u ? bus_hz : STM32H7_SDMMC_IDENT_MAX_HZ;
  uint32_t eff_ms = timeout_ms > 0u ? timeout_ms : 500u;
  uint64_t cycles = ((uint64_t)eff_hz * (uint64_t)eff_ms + 999ULL) / 1000ULL;

  if (cycles == 0ULL || cycles > 0xFFFFFFFFULL)
    {
      return 0xFFFFFFFFu;
    }

  return (uint32_t)cycles;
}

static void config_block_dpsm(SDMMC_TypeDef *sdmmcx,
                              uint32_t bus_hz,
                              uint32_t data_timeout_ms,
                              uint32_t byte_len,
                              uint32_t dblocksize,
                              bool is_rx)
{
  SDMMC_DataInitTypeDef dcfg;

  memset(&dcfg, 0, sizeof(dcfg));
  dcfg.DataTimeOut   = compute_dtimer_cycles(bus_hz, data_timeout_ms);
  dcfg.DataLength    = byte_len;
  dcfg.DataBlockSize = dblocksize;
  dcfg.TransferDir   = is_rx ? SDMMC_TRANSFER_DIR_TO_SDMMC :
                               SDMMC_TRANSFER_DIR_TO_CARD;
  dcfg.TransferMode  = SDMMC_TRANSFER_MODE_BLOCK;
  dcfg.DPSM          = SDMMC_DPSM_DISABLE;
  (void)SDMMC_ConfigData(sdmmcx, &dcfg);
}

static void reset_poll_dpsm(SDMMC_TypeDef *sdmmcx)
{
  WRITE_REG(sdmmcx->CMD, 0u);
  WRITE_REG(sdmmcx->DCTRL, SDMMC_DCTRL_FIFORST);
  WRITE_REG(sdmmcx->DCTRL, 0u);
  WRITE_REG(sdmmcx->DLEN, 0u);
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_DATA_FLAGS);
}

static os_result decode_data_r1_error(uint32_t r1)
{
  uint32_t err = r1 & SDMMC_OCR_ERRORBITS;

  if (err == 0u)
    {
      return OS_RESULT_OK;
    }

  if ((err & SDMMC_OCR_WRITE_PROT_VIOLATION) != 0u)
    {
      return SDMMC_HW_RES_DET(OS_PERMISSION_DENIED, err);
    }

  if ((err & (SDMMC_OCR_ADDR_OUT_OF_RANGE |
              SDMMC_OCR_ADDR_MISALIGNED |
              SDMMC_OCR_BLOCK_LEN_ERR)) != 0u)
    {
      return SDMMC_HW_RES_DET(OS_INVALID_ARGUMENT, err);
    }

  return SDMMC_HW_RES_DET(OS_IO_ERROR, err);
}

static os_result send_cmd_and_wait_resp(SDMMC_TypeDef *sdmmcx,
                                        os_sdmmc_cmd *cmd,
                                        os_deadline deadline,
                                        const volatile bool *abort_flag)
{
  SDMMC_CmdInitTypeDef ccfg;
  uint32_t wait_flags;
  uint32_t sta;
  bool is_abort_cmd;

  if (cmd == NULL || cmd->cmd_index >= 64u)
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  memset(&ccfg, 0, sizeof(ccfg));
  ccfg.Argument = cmd->arg;
  ccfg.CmdIndex = cmd->cmd_index;
  ccfg.WaitForInterrupt = SDMMC_WAIT_NO;
  ccfg.CPSM = SDMMC_CPSM_ENABLE;

  switch (cmd->resp_kind)
    {
      case OS_SDMMC_RESP_NONE:
        ccfg.Response = SDMMC_RESPONSE_NO;
        wait_flags = SDMMC_FLAG_CMDSENT | SDMMC_FLAG_CTIMEOUT;
        break;

      case OS_SDMMC_RESP_R2:
        ccfg.Response = SDMMC_RESPONSE_LONG;
        wait_flags = SDMMC_FLAG_CMDREND | SDMMC_FLAG_CCRCFAIL |
                     SDMMC_FLAG_CTIMEOUT;
        break;

      case OS_SDMMC_RESP_R1:
      case OS_SDMMC_RESP_R1B:
      case OS_SDMMC_RESP_R3:
      case OS_SDMMC_RESP_R6:
      case OS_SDMMC_RESP_R7:
        ccfg.Response = SDMMC_RESPONSE_SHORT;
        wait_flags = SDMMC_FLAG_CMDREND | SDMMC_FLAG_CCRCFAIL |
                     SDMMC_FLAG_CTIMEOUT;
        break;

      default:
        return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  is_abort_cmd = (cmd->flags & OS_SDMMC_CMD_FLAG_ABORT_XFER) != 0u;

  /* [D-12]: Clear SDMMC_STATIC_CMD_FLAGS (including BUSYD0END) ONLY BEFORE
   * issuing the command so R1b post-response D0 rising-edge latch is never wiped.
   */
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_CMD_FLAGS | SDMMC_FLAG_DABORT);

  if (is_abort_cmd)
    {
      __SDMMC_CMDSTOP_ENABLE(sdmmcx);
    }

  (void)SDMMC_SendCommand(sdmmcx, &ccfg);

  for (;;)
    {
      sta = sdmmcx->STA;
      if ((sta & wait_flags) != 0u && (sta & SDMMC_FLAG_CMDACT) == 0u)
        {
          break;
        }

      if (abort_flag != NULL && *abort_flag)
        {
          WRITE_REG(sdmmcx->CMD, 0u);
          __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_CMD_FLAGS | SDMMC_FLAG_DABORT);
          return SDMMC_HW_RES(OS_CANCELLED);
        }

      if (deadline_expired(deadline))
        {
          WRITE_REG(sdmmcx->CMD, 0u);
          __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_CMD_FLAGS | SDMMC_FLAG_DABORT);
          return SDMMC_HW_RES(OS_TIMEOUT);
        }
    }

  if (is_abort_cmd)
    {
      __SDMMC_CMDSTOP_DISABLE(sdmmcx);
    }

  /* [D-12]: Clear ONLY command completion flags — NEVER SDMMC_FLAG_BUSYD0END! */
  __SDMMC_CLEAR_FLAG(sdmmcx, STM32H7_SDMMC_CMD_DONE_FLAGS);

  if ((sta & SDMMC_FLAG_CTIMEOUT) != 0u)
    {
      return SDMMC_HW_RES_DET(OS_TIMEOUT, sta);
    }

  if ((sta & SDMMC_FLAG_CCRCFAIL) != 0u &&
      cmd->resp_kind != OS_SDMMC_RESP_R3)
    {
      return SDMMC_HW_RES_DET(OS_IO_ERROR, sta);
    }

  if (cmd->resp_kind == OS_SDMMC_RESP_NONE)
    {
      return OS_RESULT_OK;
    }

  if (cmd->resp_kind == OS_SDMMC_RESP_R2)
    {
      cmd->resp[0] = SDMMC_GetResponse(sdmmcx, SDMMC_RESP1);
      cmd->resp[1] = SDMMC_GetResponse(sdmmcx, SDMMC_RESP2);
      cmd->resp[2] = SDMMC_GetResponse(sdmmcx, SDMMC_RESP3);
      cmd->resp[3] = SDMMC_GetResponse(sdmmcx, SDMMC_RESP4);
      return OS_RESULT_OK;
    }

  if (cmd->resp_kind != OS_SDMMC_RESP_R3 &&
      SDMMC_GetCommandResponse(sdmmcx) != cmd->cmd_index)
    {
      return SDMMC_HW_RES_DET(OS_IO_ERROR, SDMMC_GetCommandResponse(sdmmcx));
    }

  cmd->resp[0] = SDMMC_GetResponse(sdmmcx, SDMMC_RESP1);
  return OS_RESULT_OK;
}

static void stm32h7_sdmmc_abort_halt(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  irqstate_t flags;
  bool wake_busy = false;

  if (!port->bus_acquired || port->sdmmcx == NULL)
    {
      return;
    }

  flags = spin_lock_irqsave(&port->lock);
  abort_halt_hw_locked(port->sdmmcx);
  port->xfer_active = false;
  port->active_is_dma = false;
  port->tx_buf = NULL;
  port->rx_buf = NULL;
  port->xfer_len = 0u;
  port->xfer_offset = 0u;
  port->busy_done = false;
  if (port->waiting_busy)
    {
      port->waiting_busy = false;
      wake_busy = true;
    }
  spin_unlock_irqrestore(&port->lock, flags);

  if (wake_busy)
    {
      (void)nxsem_post(&port->busy_sem);
    }
}

/* [B4-3]: Pure semaphore wakeup hook (zero hardware register access) */
static void stm32h7_sdmmc_wake_waiters(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port;
  irqstate_t flags;
  bool wake_busy = false;

  if (hc == NULL)
    {
      return;
    }

  port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  flags = spin_lock_irqsave(&port->lock);
  if (port->waiting_busy)
    {
      wake_busy = true;
    }
  spin_unlock_irqrestore(&port->lock, flags);

  if (wake_busy)
    {
      (void)nxsem_post(&port->busy_sem);
    }
}

static void stm32h7_sdmmc_power_off(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);

  if (!port->bus_acquired || port->sdmmcx == NULL)
    {
      return;
    }

  (void)SDMMC_PowerState_OFF(port->sdmmcx);
  port->bus_hz = 0u;
}

/* [D-3]: Paired peripheral clock + NVIC IRQ session acquisition */
static os_result stm32h7_sdmmc_acquire_bus_hw(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  uint32_t kernel_hz;
  irqstate_t flags;
  os_result res;

  if (port->bus_acquired)
    {
      return OS_RESULT_OK;
    }

  OS_TRY(os_device_clock_enable(port->dev));

  kernel_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  if (kernel_hz == 0u || kernel_hz > STM32H7_SDMMC_MAX_KER_HZ)
    {
      os_device_clock_disable(port->dev);
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

  flags = spin_lock_irqsave(&port->lock);
  abort_halt_hw_locked(port->sdmmcx);
  (void)SDMMC_PowerState_OFF(port->sdmmcx);
  port->xfer_active = false;
  port->waiting_busy = false;
  port->busy_done = false;
  port->bus_hz = 0u;
  spin_unlock_irqrestore(&port->lock, flags);

  os_typed_sem_drain(&port->busy_sem);

  if (port->transport_mode != OS_TRANSPORT_POLL)
    {
      res = os_device_irq_enable(port->dev);
      if (res.code != OS_OK)
        {
          os_device_clock_disable(port->dev);
          return res;
        }
    }

  port->bus_acquired = true;
  return OS_RESULT_OK;
}

/* [D-3]: Symmetric quiesce + PowerState_OFF + NVIC disable + peripheral clock park */
static void stm32h7_sdmmc_release_bus_hw(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);

  if (!port->bus_acquired)
    {
      return;
    }

  stm32h7_sdmmc_abort_halt(hc);
  stm32h7_sdmmc_power_off(hc);

  if (port->transport_mode != OS_TRANSPORT_POLL)
    {
      os_device_irq_disable(port->dev);
    }

  port->bus_acquired = false;
  os_device_clock_disable(port->dev);
}

/* Silicon Law 2 & 3: >= 74 clocks at <= 400 kHz with PWRSAV=DISABLE & HWFC_EN=ENABLE */
static os_result stm32h7_sdmmc_power_up_clocks(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  SDMMC_InitTypeDef init;
  uint32_t kernel_hz;
  uint32_t clkdiv = 0u;
  uint32_t actual_hz = 0u;

  if (!port->bus_acquired)
    {
      return SDMMC_HW_RES(OS_INVALID_CONTEXT);
    }

  OS_TRY(stm32h7_gpio_set_claimed_pin_open_drain(
      port->hw_cfg->cmd_pin.port_index, port->cmd_line, false));

  kernel_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  OS_TRY(compute_clkdiv(kernel_hz, STM32H7_SDMMC_IDENT_MAX_HZ,
                        &clkdiv, &actual_hz));
  if (actual_hz > STM32H7_SDMMC_IDENT_MAX_HZ)
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

  memset(&init, 0, sizeof(init));
  init.ClockEdge           = SDMMC_CLOCK_EDGE_RISING;
  init.ClockPowerSave      = SDMMC_CLOCK_POWER_SAVE_DISABLE;
  init.BusWide             = SDMMC_BUS_WIDE_1B;
  init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_ENABLE;
  init.ClockDiv            = clkdiv;
  (void)SDMMC_Init(port->sdmmcx, init);

  (void)SDMMC_PowerState_ON(port->sdmmcx);
  port->bus_hz = actual_hz;

  os_typed_sleep_us(STM32H7_SDMMC_POWERUP_US);
  return OS_RESULT_OK;
}

static os_result stm32h7_sdmmc_set_bus(os_sdmmc_hc_backend *hc,
                                       const os_sdmmc_bus_config *cfg,
                                       uint32_t *out_actual_hz)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  SDMMC_InitTypeDef init;
  uint32_t kernel_hz;
  uint32_t bus_wide = SDMMC_BUS_WIDE_1B;
  uint32_t clkdiv = 0u;
  uint32_t actual_hz = 0u;

  if (!port->bus_acquired || cfg == NULL)
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  if ((uint8_t)cfg->width > port->hw_cfg->bus_width ||
      !map_bus_wide(cfg->width, &bus_wide))
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  /* [D-11]: Switch CMD pin between AF_OD (eMMC CMD1..CMD3) and AF_PP */
  OS_TRY(stm32h7_gpio_set_claimed_pin_open_drain(
      port->hw_cfg->cmd_pin.port_index, port->cmd_line, cfg->open_drain_cmd));

  kernel_hz = stm32h7_periph_clock_hz(port->hw_cfg->hal_periph_clk);
  OS_TRY(compute_clkdiv(kernel_hz, cfg->target_hz, &clkdiv, &actual_hz));
  if (cfg->timing == OS_SDMMC_TIMING_IDENT &&
      actual_hz > STM32H7_SDMMC_IDENT_MAX_HZ)
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

  memset(&init, 0, sizeof(init));
  init.ClockEdge           = SDMMC_CLOCK_EDGE_RISING;
  init.ClockPowerSave      = cfg->power_save ? SDMMC_CLOCK_POWER_SAVE_ENABLE :
                                               SDMMC_CLOCK_POWER_SAVE_DISABLE;
  init.BusWide             = bus_wide;
  init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_ENABLE;
  init.ClockDiv            = clkdiv;
  (void)SDMMC_Init(port->sdmmcx, init);

  port->bus_hz = actual_hz;
  if (out_actual_hz != NULL)
    {
      *out_actual_hz = actual_hz;
    }

  return OS_RESULT_OK;
}

static os_result stm32h7_sdmmc_get_slot_signals(os_sdmmc_hc_backend *hc,
                                                bool *out_card_present,
                                                bool *out_write_protected)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  bool present = true;
  bool wp = false;

  if (port->hw_cfg->cd_pin != NULL)
    {
      bool high = false;
      OS_TRY(stm32h7_gpio_read_claimed_pin(
          port->hw_cfg->cd_pin->port_index, port->cd_line, &high));
      present = port->hw_cfg->cd_active_low ? !high : high;
    }

  if (port->hw_cfg->wp_pin != NULL)
    {
      bool high = false;
      OS_TRY(stm32h7_gpio_read_claimed_pin(
          port->hw_cfg->wp_pin->port_index, port->wp_line, &high));
      wp = port->hw_cfg->wp_active_low ? !high : high;
    }

  if (out_card_present != NULL)
    {
      *out_card_present = present;
    }
  if (out_write_protected != NULL)
    {
      *out_write_protected = wp;
    }

  return OS_RESULT_OK;
}

static os_result stm32h7_sdmmc_exec_cmd(os_sdmmc_hc_backend *hc,
                                        os_sdmmc_cmd *cmd,
                                        os_deadline deadline,
                                        const volatile bool *abort_flag)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);

  if (!port->bus_acquired)
    {
      return SDMMC_HW_RES(OS_INVALID_CONTEXT);
    }

  return send_cmd_and_wait_resp(port->sdmmcx, cmd, deadline, abort_flag);
}

/* [D-12] & [B4-3]: Race-free BUSYD0END edge-latch busy wait with <= 50 us fast
 * probe, busy_done vs abort_halt separation, and exact deadline semaphore wait.
 */
static os_result stm32h7_sdmmc_wait_busy(os_sdmmc_hc_backend *hc,
                                         os_deadline deadline,
                                         const volatile bool *abort_flag)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  SDMMC_TypeDef *sdmmcx = port->sdmmcx;
  uint64_t spin_until_ns;
  irqstate_t flags;

  if (!port->bus_acquired)
    {
      return SDMMC_HW_RES(OS_INVALID_CONTEXT);
    }

  if (abort_flag != NULL && *abort_flag)
    {
      return SDMMC_HW_RES(OS_CANCELLED);
    }

  if (!__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0))
    {
      __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END);
      return OS_RESULT_OK;
    }

  spin_until_ns = os_typed_now_ns() + UINT64_C(50000);
  for (;;)
    {
      if (abort_flag != NULL && *abort_flag)
        {
          return SDMMC_HW_RES(OS_CANCELLED);
        }

      if (!__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0) ||
          __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END))
        {
          __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END);
          return OS_RESULT_OK;
        }

      if (deadline_expired(deadline))
        {
          return SDMMC_HW_RES(OS_TIMEOUT);
        }

      if (os_typed_now_ns() >= spin_until_ns)
        {
          break;
        }
    }

  if (port->transport_mode == OS_TRANSPORT_POLL)
    {
      for (;;)
        {
          if (abort_flag != NULL && *abort_flag)
            {
              return SDMMC_HW_RES(OS_CANCELLED);
            }

          if (!__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0) ||
              __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END))
            {
              __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END);
              return OS_RESULT_OK;
            }

          if (deadline_expired(deadline))
            {
              return SDMMC_HW_RES(OS_TIMEOUT);
            }

          os_typed_sleep_us(200u);
        }
    }

  os_typed_sem_drain(&port->busy_sem);

  flags = spin_lock_irqsave(&port->lock);
  if (abort_flag != NULL && *abort_flag)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return SDMMC_HW_RES(OS_CANCELLED);
    }

  port->waiting_busy = true;
  port->busy_done = false;
  __SDMMC_ENABLE_IT(sdmmcx, SDMMC_IT_BUSYD0END);
  if (!__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0) ||
      __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END))
    {
      __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_BUSYD0END);
      __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END);
      port->waiting_busy = false;
      spin_unlock_irqrestore(&port->lock, flags);
      return OS_RESULT_OK;
    }
  spin_unlock_irqrestore(&port->lock, flags);

  for (;;)
    {
      os_result wait_res = os_typed_sem_wait_deadline(&port->busy_sem,
                                                      deadline,
                                                      OS_DOMAIN_STORAGE);

      flags = spin_lock_irqsave(&port->lock);
      if ((abort_flag != NULL && *abort_flag) ||
          (!port->waiting_busy && !port->busy_done))
        {
          __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_BUSYD0END);
          port->waiting_busy = false;
          port->busy_done = false;
          spin_unlock_irqrestore(&port->lock, flags);
          os_typed_sem_drain(&port->busy_sem);
          return SDMMC_HW_RES(OS_CANCELLED);
        }

      if (port->busy_done ||
          !__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0) ||
          __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END))
        {
          __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_BUSYD0END);
          __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END);
          port->waiting_busy = false;
          port->busy_done = false;
          spin_unlock_irqrestore(&port->lock, flags);
          os_typed_sem_drain(&port->busy_sem);
          return OS_RESULT_OK;
        }

      if (wait_res.code != OS_OK)
        {
          __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_BUSYD0END);
          port->waiting_busy = false;
          port->busy_done = false;
          spin_unlock_irqrestore(&port->lock, flags);
          os_typed_sem_drain(&port->busy_sem);
          return wait_res;
        }

      spin_unlock_irqrestore(&port->lock, flags);
    }
}

/* Silicon Law 4 & 5: Atomic CMDTRANS + 32-bit FIFO polling (zero SDMMC_GetFIFOCount) */
static os_result stm32h7_sdmmc_xfer_poll(os_sdmmc_hc_backend *hc,
                                         os_sdmmc_cmd *cmd,
                                         const uint8_t *tx_buf,
                                         uint8_t *rx_buf,
                                         uint32_t byte_len,
                                         uint8_t block_size_log2,
                                         uint32_t data_timeout_ms,
                                         os_deadline deadline,
                                         const volatile bool *abort_flag)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  SDMMC_TypeDef *sdmmcx = port->sdmmcx;
  uint32_t dblocksize = 0u;
  uint32_t offset = 0u;
  uint32_t sta;
  os_result res;

  if (!port->bus_acquired || cmd == NULL || byte_len == 0u ||
      byte_len > STM32H7_SDMMC_MAX_DATA_BYTES ||
      ((tx_buf == NULL) == (rx_buf == NULL)) ||
      !map_block_size(block_size_log2, &dblocksize) ||
      (byte_len % (UINT32_C(1) << block_size_log2)) != 0u)
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  WRITE_REG(sdmmcx->IDMACTRL, SDMMC_DISABLE_IDMA);
  WRITE_REG(sdmmcx->DCTRL, 0u);
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_FLAGS);

  config_block_dpsm(sdmmcx, port->bus_hz, data_timeout_ms,
                    byte_len, dblocksize, rx_buf != NULL);

  __SDMMC_CMDTRANS_ENABLE(sdmmcx);
  res = send_cmd_and_wait_resp(sdmmcx, cmd, deadline, abort_flag);
  if (res.code != OS_OK)
    {
      reset_poll_dpsm(sdmmcx);
      return res;
    }

  res = decode_data_r1_error(cmd->resp[0]);
  if (res.code != OS_OK)
    {
      reset_poll_dpsm(sdmmcx);
      return res;
    }

  if (rx_buf != NULL)
    {
      for (;;)
        {
          bool progressed = false;
          uint32_t i;

          while ((byte_len - offset) >= 32u &&
                 __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_RXFIFOHF))
            {
              for (i = 0u; i < 8u; i++)
                {
                  uint32_t word = SDMMC_ReadFIFO(sdmmcx);
                  memcpy(&rx_buf[offset], &word, 4u);
                  offset += 4u;
                }
              progressed = true;
            }

          while (offset < byte_len &&
                 !__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_RXFIFOE))
            {
              uint32_t word = SDMMC_ReadFIFO(sdmmcx);
              uint32_t chunk = (byte_len - offset) >= 4u ? 4u : (byte_len - offset);
              memcpy(&rx_buf[offset], &word, chunk);
              offset += chunk;
              progressed = true;
            }

          sta = sdmmcx->STA;
          if ((sta & (STM32H7_SDMMC_DATA_ERR_FLAGS | SDMMC_FLAG_DATAEND)) != 0u)
            {
              while (offset < byte_len &&
                     !__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_RXFIFOE))
                {
                  uint32_t word = SDMMC_ReadFIFO(sdmmcx);
                  uint32_t chunk = (byte_len - offset) >= 4u ? 4u : (byte_len - offset);
                  memcpy(&rx_buf[offset], &word, chunk);
                  offset += chunk;
                }
              break;
            }

          if (!progressed)
            {
              if (abort_flag != NULL && *abort_flag)
                {
                  reset_poll_dpsm(sdmmcx);
                  return SDMMC_HW_RES(OS_CANCELLED);
                }

              if (deadline_expired(deadline))
                {
                  reset_poll_dpsm(sdmmcx);
                  return SDMMC_HW_RES(OS_TIMEOUT);
                }
            }
        }
    }
  else
    {
      for (;;)
        {
          bool progressed = false;
          uint32_t i;

          while ((byte_len - offset) >= 32u &&
                 __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_TXFIFOHE))
            {
              for (i = 0u; i < 8u; i++)
                {
                  uint32_t word = 0u;
                  memcpy(&word, &tx_buf[offset], 4u);
                  (void)SDMMC_WriteFIFO(sdmmcx, &word);
                  offset += 4u;
                }
              progressed = true;
            }

          while (offset < byte_len &&
                 !__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_TXFIFOF))
            {
              uint32_t word = 0u;
              uint32_t chunk = (byte_len - offset) >= 4u ? 4u : (byte_len - offset);
              memcpy(&word, &tx_buf[offset], chunk);
              (void)SDMMC_WriteFIFO(sdmmcx, &word);
              offset += chunk;
              progressed = true;
            }

          sta = sdmmcx->STA;
          if ((sta & (STM32H7_SDMMC_DATA_ERR_FLAGS | SDMMC_FLAG_DATAEND)) != 0u)
            {
              break;
            }

          if (!progressed)
            {
              if (abort_flag != NULL && *abort_flag)
                {
                  reset_poll_dpsm(sdmmcx);
                  return SDMMC_HW_RES(OS_CANCELLED);
                }

              if (deadline_expired(deadline))
                {
                  reset_poll_dpsm(sdmmcx);
                  return SDMMC_HW_RES(OS_TIMEOUT);
                }
            }
        }
    }

  __SDMMC_CMDTRANS_DISABLE(sdmmcx);
  sta = sdmmcx->STA;
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_DATA_FLAGS);

  if ((sta & SDMMC_FLAG_DTIMEOUT) != 0u)
    {
      return SDMMC_HW_RES_DET(OS_TIMEOUT, sta);
    }
  if ((sta & STM32H7_SDMMC_DATA_ERR_FLAGS) != 0u || offset < byte_len)
    {
      return SDMMC_HW_RES_DET(OS_IO_ERROR, sta);
    }

  return OS_RESULT_OK;
}

/* Silicon Law 4 & 5: IRQ fixed 8-word (32B) half-FIFO bursts (zero SDMMC_GetFIFOCount) */
static os_result stm32h7_sdmmc_xfer_irq(os_sdmmc_hc_backend *hc,
                                        os_sdmmc_cmd *cmd,
                                        const uint8_t *tx_buf,
                                        uint8_t *rx_buf,
                                        uint32_t byte_len,
                                        uint8_t block_size_log2,
                                        uint32_t data_timeout_ms)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  SDMMC_TypeDef *sdmmcx = port->sdmmcx;
  uint32_t dblocksize = 0u;
  uint32_t it_mask;
  os_deadline cmd_dl;
  irqstate_t flags;
  os_result res;

  if (!port->bus_acquired || cmd == NULL || byte_len == 0u ||
      byte_len > STM32H7_SDMMC_MAX_DATA_BYTES ||
      (byte_len & 3u) != 0u ||
      ((tx_buf == NULL) == (rx_buf == NULL)) ||
      !map_block_size(block_size_log2, &dblocksize) ||
      (byte_len % (UINT32_C(1) << block_size_log2)) != 0u)
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (port->xfer_active)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return SDMMC_HW_RES(OS_BUSY);
    }
  port->xfer_active = true;
  port->active_is_dma = false;
  port->tx_buf = tx_buf;
  port->rx_buf = rx_buf;
  port->xfer_len = byte_len;
  port->xfer_offset = 0u;
  __SDMMC_DISABLE_IT(sdmmcx, STM32H7_SDMMC_ALL_XFER_IT);
  WRITE_REG(sdmmcx->IDMACTRL, SDMMC_DISABLE_IDMA);
  WRITE_REG(sdmmcx->DCTRL, 0u);
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_FLAGS);
  spin_unlock_irqrestore(&port->lock, flags);

  config_block_dpsm(sdmmcx, port->bus_hz, data_timeout_ms,
                    byte_len, dblocksize, rx_buf != NULL);

  cmd_dl = OS_DEADLINE_MS(data_timeout_ms > 0u ? data_timeout_ms : 500u);
  __SDMMC_CMDTRANS_ENABLE(sdmmcx);
  res = send_cmd_and_wait_resp(sdmmcx, cmd, cmd_dl, &port->slot.abort_requested);
  if (res.code == OS_OK)
    {
      res = decode_data_r1_error(cmd->resp[0]);
    }

  if (res.code != OS_OK)
    {
      flags = spin_lock_irqsave(&port->lock);
      abort_halt_hw_locked(sdmmcx);
      port->xfer_active = false;
      port->tx_buf = NULL;
      port->rx_buf = NULL;
      port->xfer_len = 0u;
      spin_unlock_irqrestore(&port->lock, flags);
      return res;
    }

  it_mask = SDMMC_IT_DCRCFAIL | SDMMC_IT_DTIMEOUT |
            SDMMC_IT_RXOVERR  | SDMMC_IT_TXUNDERR |
            SDMMC_IT_DATAEND  |
            (rx_buf != NULL ? SDMMC_IT_RXFIFOHF : SDMMC_IT_TXFIFOHE);

  flags = spin_lock_irqsave(&port->lock);
  if (port->xfer_active)
    {
      __SDMMC_ENABLE_IT(sdmmcx, it_mask);
    }
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

/* Silicon Law 4 & 6: Single-buffer IDMA + CMDTRANS + STM32H7_SDMMC_IT_IDMATE */
static os_result stm32h7_sdmmc_xfer_dma(os_sdmmc_hc_backend *hc,
                                        os_sdmmc_cmd *cmd,
                                        uintptr_t safe_dma_addr,
                                        bool is_rx,
                                        uint32_t byte_len,
                                        uint8_t block_size_log2,
                                        uint32_t data_timeout_ms)
{
  stm32h7_sdmmc_port *port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  SDMMC_TypeDef *sdmmcx = port->sdmmcx;
  uint32_t dblocksize = 0u;
  uint32_t it_mask;
  os_deadline cmd_dl;
  irqstate_t flags;
  os_result res;

  if (!port->bus_acquired || cmd == NULL || safe_dma_addr == 0u ||
      (safe_dma_addr & 3u) != 0u ||
      byte_len == 0u || byte_len > STM32H7_SDMMC_MAX_DATA_BYTES ||
      !map_block_size(block_size_log2, &dblocksize) ||
      (byte_len % (UINT32_C(1) << block_size_log2)) != 0u)
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&port->lock);
  if (port->xfer_active)
    {
      spin_unlock_irqrestore(&port->lock, flags);
      return SDMMC_HW_RES(OS_BUSY);
    }
  port->xfer_active = true;
  port->active_is_dma = true;
  port->tx_buf = NULL;
  port->rx_buf = NULL;
  port->xfer_len = byte_len;
  port->xfer_offset = 0u;
  __SDMMC_DISABLE_IT(sdmmcx, STM32H7_SDMMC_ALL_XFER_IT);
  WRITE_REG(sdmmcx->IDMACTRL, SDMMC_DISABLE_IDMA);
  WRITE_REG(sdmmcx->DCTRL, 0u);
  __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_FLAGS);
  spin_unlock_irqrestore(&port->lock, flags);

  config_block_dpsm(sdmmcx, port->bus_hz, data_timeout_ms,
                    byte_len, dblocksize, is_rx);

  WRITE_REG(sdmmcx->IDMABASE0, (uint32_t)safe_dma_addr);
  WRITE_REG(sdmmcx->IDMACTRL, SDMMC_ENABLE_IDMA_SINGLE_BUFF);
  __SDMMC_CMDTRANS_ENABLE(sdmmcx);

  cmd_dl = OS_DEADLINE_MS(data_timeout_ms > 0u ? data_timeout_ms : 500u);
  res = send_cmd_and_wait_resp(sdmmcx, cmd, cmd_dl, &port->slot.abort_requested);
  if (res.code == OS_OK)
    {
      res = decode_data_r1_error(cmd->resp[0]);
    }

  if (res.code != OS_OK)
    {
      flags = spin_lock_irqsave(&port->lock);
      abort_halt_hw_locked(sdmmcx);
      port->xfer_active = false;
      port->active_is_dma = false;
      port->xfer_len = 0u;
      spin_unlock_irqrestore(&port->lock, flags);
      return res;
    }

  it_mask = SDMMC_IT_DCRCFAIL | SDMMC_IT_DTIMEOUT |
            SDMMC_IT_RXOVERR  | SDMMC_IT_TXUNDERR |
            SDMMC_IT_DATAEND  | STM32H7_SDMMC_IT_IDMATE;

  flags = spin_lock_irqsave(&port->lock);
  if (port->xfer_active)
    {
      __SDMMC_ENABLE_IT(sdmmcx, it_mask);
    }
  spin_unlock_irqrestore(&port->lock, flags);
  return OS_RESULT_OK;
}

static void stm32h7_sdmmc_irq_handler(os_irq_listener *self)
{
  stm32h7_sdmmc_port *port =
      OS_CONTAINER_OF(self, stm32h7_sdmmc_port, irq_listener);
  SDMMC_TypeDef *sdmmcx = port->sdmmcx;
  irqstate_t flags;
  uint32_t sta;
  uint32_t mask;
  bool wake_busy = false;
  bool notify_xfer = false;
  os_result xfer_res = OS_RESULT_OK;

  flags = spin_lock_irqsave(&port->lock);
  sta = sdmmcx->STA;
  mask = sdmmcx->MASK;

  if ((mask & SDMMC_IT_BUSYD0END) != 0u &&
      ((sta & SDMMC_FLAG_BUSYD0END) != 0u ||
       (sta & SDMMC_FLAG_BUSYD0) == 0u))
    {
      __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_BUSYD0END);
      __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_FLAG_BUSYD0END);
      if (port->waiting_busy)
        {
          port->busy_done = true;
          port->waiting_busy = false;
          wake_busy = true;
        }
    }

  if (port->xfer_active)
    {
      if (!port->active_is_dma)
        {
          uint32_t i;

          if (port->rx_buf != NULL)
            {
              while ((port->xfer_len - port->xfer_offset) >= 32u &&
                     __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_RXFIFOHF))
                {
                  for (i = 0u; i < 8u; i++)
                    {
                      uint32_t word = SDMMC_ReadFIFO(sdmmcx);
                      memcpy(&port->rx_buf[port->xfer_offset], &word, 4u);
                      port->xfer_offset += 4u;
                    }
                }
              if (port->xfer_offset >= port->xfer_len)
                {
                  __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_RXFIFOHF);
                }
            }
          else if (port->tx_buf != NULL)
            {
              while ((port->xfer_len - port->xfer_offset) >= 32u &&
                     __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_TXFIFOHE))
                {
                  for (i = 0u; i < 8u; i++)
                    {
                      uint32_t word = 0u;
                      memcpy(&word, &port->tx_buf[port->xfer_offset], 4u);
                      (void)SDMMC_WriteFIFO(sdmmcx, &word);
                      port->xfer_offset += 4u;
                    }
                }
              /* [B4-2]: When < 8 words (< 32B) remain and TXFIFOHE guarantees
               * >= 8 free FIFO slots, drain remaining 4B-aligned tail words.
               */
              if (port->xfer_offset < port->xfer_len &&
                  __SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_TXFIFOHE))
                {
                  while (port->xfer_offset < port->xfer_len)
                    {
                      uint32_t word = 0u;
                      memcpy(&word, &port->tx_buf[port->xfer_offset], 4u);
                      (void)SDMMC_WriteFIFO(sdmmcx, &word);
                      port->xfer_offset += 4u;
                    }
                }
              if (port->xfer_offset >= port->xfer_len)
                {
                  __SDMMC_DISABLE_IT(sdmmcx, SDMMC_IT_TXFIFOHE);
                }
            }
        }

      sta = sdmmcx->STA;
      if ((sta & STM32H7_SDMMC_DATA_ERR_FLAGS) != 0u)
        {
          xfer_res = (sta & SDMMC_FLAG_DTIMEOUT) != 0u
                       ? SDMMC_HW_RES_DET(OS_TIMEOUT, sta)
                       : SDMMC_HW_RES_DET(OS_IO_ERROR, sta);
          abort_halt_hw_locked(sdmmcx);
          port->xfer_active = false;
          port->active_is_dma = false;
          port->tx_buf = NULL;
          port->rx_buf = NULL;
          notify_xfer = true;
        }
      else if ((sta & SDMMC_FLAG_DATAEND) != 0u)
        {
          /* [B4-2]: Drain any residual !RXFIFOE words BEFORE resetting DCTRL
           * or comparing xfer_offset against xfer_len.
           */
          if (!port->active_is_dma && port->rx_buf != NULL)
            {
              while (port->xfer_offset < port->xfer_len &&
                     !__SDMMC_GET_FLAG(sdmmcx, SDMMC_FLAG_RXFIFOE))
                {
                  uint32_t word = SDMMC_ReadFIFO(sdmmcx);
                  uint32_t chunk = (port->xfer_len - port->xfer_offset) >= 4u
                                     ? 4u
                                     : (port->xfer_len - port->xfer_offset);
                  memcpy(&port->rx_buf[port->xfer_offset], &word, chunk);
                  port->xfer_offset += chunk;
                }
            }

          sta = sdmmcx->STA;
          if ((sta & STM32H7_SDMMC_DATA_ERR_FLAGS) != 0u)
            {
              xfer_res = (sta & SDMMC_FLAG_DTIMEOUT) != 0u
                           ? SDMMC_HW_RES_DET(OS_TIMEOUT, sta)
                           : SDMMC_HW_RES_DET(OS_IO_ERROR, sta);
              abort_halt_hw_locked(sdmmcx);
            }
          else
            {
              __SDMMC_DISABLE_IT(sdmmcx,
                                 SDMMC_IT_DATAEND  | SDMMC_IT_DCRCFAIL |
                                 SDMMC_IT_DTIMEOUT | SDMMC_IT_RXOVERR  |
                                 SDMMC_IT_TXUNDERR | SDMMC_IT_RXFIFOHF |
                                 SDMMC_IT_TXFIFOHE | SDMMC_IT_IDMABTC  |
                                 STM32H7_SDMMC_IT_IDMATE);
              WRITE_REG(sdmmcx->CMD, 0u);
              WRITE_REG(sdmmcx->IDMACTRL, SDMMC_DISABLE_IDMA);
              WRITE_REG(sdmmcx->DLEN, 0u);
              WRITE_REG(sdmmcx->DCTRL, 0u);
              __SDMMC_CLEAR_FLAG(sdmmcx, SDMMC_STATIC_DATA_FLAGS);

              if (!port->active_is_dma && port->xfer_offset != port->xfer_len)
                {
                  xfer_res = SDMMC_HW_RES_DET(OS_IO_ERROR, sta);
                }
              else
                {
                  xfer_res = OS_RESULT_OK;
                }
            }

          port->xfer_active = false;
          port->active_is_dma = false;
          port->tx_buf = NULL;
          port->rx_buf = NULL;
          notify_xfer = true;
        }
    }

  spin_unlock_irqrestore(&port->lock, flags);

  if (wake_busy)
    {
      (void)nxsem_post(&port->busy_sem);
    }

  if (notify_xfer)
    {
      os_sdmmc_hc_notify_xfer_done(&port->slot, xfer_res);
    }
}

/* [ARCH-B4-1]: Tear down controller port before config_arena is wiped on
 * cross-DTB reboot (or on probe failure rollback). Never dereferences hw_cfg.
 */
static void stm32h7_sdmmc_deinit_hw(os_sdmmc_hc_backend *hc)
{
  stm32h7_sdmmc_port *port;

  if (hc == NULL)
    {
      return;
    }

  port = OS_CONTAINER_OF(hc, stm32h7_sdmmc_port, hc);
  if (port->bus_acquired)
    {
      stm32h7_sdmmc_release_bus_hw(&port->hc);
    }

  if (port->irq_attached)
    {
      stm32h7_irq_detach(port->attached_irqn);
      port->irq_attached = false;
    }

  if (port->busy_sem_inited)
    {
      (void)nxsem_destroy(&port->busy_sem);
      port->busy_sem_inited = false;
    }

  port->hc.ops             = NULL;
  port->irq_listener.on_irq = NULL;
  port->dev                = NULL;
  port->hw_cfg             = NULL;
  port->sdmmcx             = NULL;
  port->tx_buf             = NULL;
  port->rx_buf             = NULL;
  port->xfer_len           = 0u;
  port->xfer_offset        = 0u;
  port->bus_hz             = 0u;
  port->attached_irqn      = (IRQn_Type)0;
  port->transport_mode     = 0u;
  port->cmd_line           = 0u;
  port->cd_line            = 0u;
  port->wp_line            = 0u;
  port->active_is_dma      = false;
  port->xfer_active        = false;
  port->waiting_busy       = false;
  port->busy_done          = false;
  port->bus_acquired       = false;
  port->in_use             = false;
}

static const os_sdmmc_hc_backend_ops g_stm32h7_sdmmc_ops =
{
  .acquire_bus_hw   = stm32h7_sdmmc_acquire_bus_hw,
  .release_bus_hw   = stm32h7_sdmmc_release_bus_hw,
  .set_bus          = stm32h7_sdmmc_set_bus,
  .power_up_clocks  = stm32h7_sdmmc_power_up_clocks,
  .power_off        = stm32h7_sdmmc_power_off,
  .get_slot_signals = stm32h7_sdmmc_get_slot_signals,
  .exec_cmd         = stm32h7_sdmmc_exec_cmd,
  .wait_busy        = stm32h7_sdmmc_wait_busy,
  .xfer_poll        = stm32h7_sdmmc_xfer_poll,
  .xfer_irq         = stm32h7_sdmmc_xfer_irq,
  .xfer_dma         = stm32h7_sdmmc_xfer_dma,
  .abort_halt       = stm32h7_sdmmc_abort_halt,
  .wake_waiters     = stm32h7_sdmmc_wake_waiters,
  .deinit_hw        = stm32h7_sdmmc_deinit_hw
};

static bool validate_hw_config(const struct stm32h7_sdmmc_driver_config *cfg,
                               uint8_t *out_cmd_line,
                               uint8_t *out_cd_line,
                               uint8_t *out_wp_line)
{
  if (cfg == NULL || cfg->instance == NULL)
    {
      return false;
    }

  if (cfg->instance_number == 1u)
    {
      if (cfg->instance != SDMMC1 ||
          cfg->register_base != (uint32_t)SDMMC1_BASE ||
          cfg->idma_master_id != STM32H7_SDMMC1_IDMA_MASTER_ID ||
          cfg->irqn != SDMMC1_IRQn)
        {
          return false;
        }
    }
  else if (cfg->instance_number == 2u)
    {
      if (cfg->instance != SDMMC2 ||
          cfg->register_base != (uint32_t)SDMMC2_BASE ||
          cfg->idma_master_id != STM32H7_SDMMC2_IDMA_MASTER_ID ||
          cfg->irqn != SDMMC2_IRQn)
        {
          return false;
        }
    }
  else
    {
      return false;
    }

  if (cfg->hal_periph_clk != RCC_PERIPHCLK_SDMMC ||
      cfg->irq_priority < 8u || cfg->irq_priority > 15u ||
      cfg->media_policy > (uint8_t)OS_SDMMC_MEDIA_EMMC_ONLY)
    {
      return false;
    }

  if (!extract_pin_line(&cfg->ck_pin, NULL) ||
      !extract_pin_line(&cfg->cmd_pin, out_cmd_line) ||
      !extract_pin_line(&cfg->d0_pin, NULL))
    {
      return false;
    }

  if (cfg->bus_width == (uint8_t)OS_SDMMC_BUS_WIDTH_1B)
    {
      if (cfg->d1_pin != NULL || cfg->d2_pin != NULL || cfg->d3_pin != NULL ||
          cfg->d4_pin != NULL || cfg->d5_pin != NULL || cfg->d6_pin != NULL ||
          cfg->d7_pin != NULL)
        {
          return false;
        }
    }
  else if (cfg->bus_width == (uint8_t)OS_SDMMC_BUS_WIDTH_4B)
    {
      if (!extract_pin_line(cfg->d1_pin, NULL) ||
          !extract_pin_line(cfg->d2_pin, NULL) ||
          !extract_pin_line(cfg->d3_pin, NULL) ||
          cfg->d4_pin != NULL || cfg->d5_pin != NULL ||
          cfg->d6_pin != NULL || cfg->d7_pin != NULL)
        {
          return false;
        }
    }
  else if (cfg->bus_width == (uint8_t)OS_SDMMC_BUS_WIDTH_8B)
    {
      if (!extract_pin_line(cfg->d1_pin, NULL) ||
          !extract_pin_line(cfg->d2_pin, NULL) ||
          !extract_pin_line(cfg->d3_pin, NULL) ||
          !extract_pin_line(cfg->d4_pin, NULL) ||
          !extract_pin_line(cfg->d5_pin, NULL) ||
          !extract_pin_line(cfg->d6_pin, NULL) ||
          !extract_pin_line(cfg->d7_pin, NULL))
        {
          return false;
        }
    }
  else
    {
      return false;
    }

  *out_cd_line = 0u;
  if (cfg->cd_pin != NULL && !extract_pin_line(cfg->cd_pin, out_cd_line))
    {
      return false;
    }

  *out_wp_line = 0u;
  if (cfg->wp_pin != NULL && !extract_pin_line(cfg->wp_pin, out_wp_line))
    {
      return false;
    }

  return true;
}

static os_result stm32h7_sdmmc_probe(
    const os_device_desc *dev,
    const struct stm32h7_sdmmc_driver_config *cfg)
{
  const os_block_family_config_t *fam_cfg;
  stm32h7_sdmmc_port *port;
  os_sdmmc_slot_caps caps;
  uint32_t kernel_hz;
  uint8_t cmd_line = 0u;
  uint8_t cd_line = 0u;
  uint8_t wp_line = 0u;
  os_result res;

  if (dev == NULL || dev->family != OS_FAMILY_BLOCK)
    {
      return SDMMC_HW_RES(OS_INVALID_ARGUMENT);
    }

  fam_cfg = (const os_block_family_config_t *)(uintptr_t)dev->family_config;
  if (fam_cfg == NULL ||
      fam_cfg->dma.tx_mode != fam_cfg->dma.rx_mode ||
      !validate_hw_config(cfg, &cmd_line, &cd_line, &wp_line))
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

#ifndef CONFIG_OS_DMA
  if (fam_cfg->dma.tx_mode == OS_TRANSPORT_DMA)
    {
      return SDMMC_HW_RES(OS_UNSUPPORTED);
    }
#else
  if (fam_cfg->dma.tx_mode == OS_TRANSPORT_DMA &&
      (fam_cfg->dma.tx_master_id != cfg->idma_master_id ||
       fam_cfg->dma.rx_master_id != cfg->idma_master_id))
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }
#endif

  kernel_hz = stm32h7_periph_clock_hz(cfg->hal_periph_clk);
  if (kernel_hz == 0u || kernel_hz > STM32H7_SDMMC_MAX_KER_HZ)
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

  /* [ARCH-B4-1]: Cross-DTB reboot already tore down prior ports via
   * os_sdmmc_reset_all() -> deinit_hw(); port->in_use == true here means
   * duplicate controller instances within the same DTB!
   */
  port = &g_sdmmc_ports[cfg->instance_number - 1u];
  if (port->in_use)
    {
      return SDMMC_HW_RES(OS_CONFIG_CONFLICT);
    }

  /* Boot stage holds SDMMCx AHB clock enabled during probe(); reset hardware
   * into parked PowerState_OFF without issuing any card bus commands.
   */
  abort_halt_hw_locked(cfg->instance);
  (void)SDMMC_PowerState_OFF(cfg->instance);

  spin_lock_init(&port->lock);
  if (nxsem_init(&port->busy_sem, 0, 0) != 0)
    {
      return SDMMC_HW_RES(OS_NO_MEMORY);
    }
  port->busy_sem_inited     = true;
  port->in_use              = true;
  port->dev                 = dev;
  port->hw_cfg              = cfg;
  port->sdmmcx              = cfg->instance;
  port->hc.ops              = &g_stm32h7_sdmmc_ops;
  port->irq_listener.on_irq = stm32h7_sdmmc_irq_handler;
  port->attached_irqn       = cfg->irqn;
  port->transport_mode      = fam_cfg->dma.tx_mode;
  port->cmd_line            = cmd_line;
  port->cd_line             = cd_line;
  port->wp_line             = wp_line;

  if (port->transport_mode != OS_TRANSPORT_POLL)
    {
      res = os_device_irq_attach(dev, 0u, &port->irq_listener);
      if (res.code != OS_OK)
        {
          stm32h7_sdmmc_deinit_hw(&port->hc);
          return res;
        }
      port->irq_attached = true;
    }

  memset(&caps, 0, sizeof(caps));
  caps.max_bus_width          = (os_sdmmc_bus_width)cfg->bus_width;
  caps.media_policy           = (os_sdmmc_media_policy)cfg->media_policy;
  caps.max_data_bytes         = STM32H7_SDMMC_MAX_DATA_BYTES;
  caps.removable              = cfg->removable;
  caps.has_card_detect        = (cfg->cd_pin != NULL);
  caps.has_write_protect      = (cfg->wp_pin != NULL);
  caps.supports_1v8_signaling = false;

  res = os_sdmmc_slot_init(&port->slot, dev, &port->hc, &caps);
  if (res.code != OS_OK)
    {
      /* [D-3] & [ARCH-B4-1]: Roll back IRQ listener registration & semaphore */
      stm32h7_sdmmc_deinit_hw(&port->hc);
      return res;
    }

  return OS_RESULT_OK;
}

OS_DRIVER(stm32h7_sdmmc_driver,
          struct stm32h7_sdmmc_driver_config,
          stm32h7_sdmmc_probe);
