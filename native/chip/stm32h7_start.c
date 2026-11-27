/* STM32H7 family reset entry, Stage-0 DTB check, MPU Non-Cacheable DMA domains, and SysTick */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/cache.h>
#include <nuttx/clock.h>
#include <nuttx/init.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/timers/arch_timer.h>
#include <nuttx/typed/platform.h>
#include <arch/chip/irq.h>
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_bus.h"

extern uint8_t _sbss[];
extern uint8_t _ebss[];
extern uint8_t _sdata[];
extern uint8_t _edata[];
extern const uint32_t _sidata[];
#ifdef CONFIG_ARCH_RAMFUNCS
extern const uint8_t _framfuncs[];
extern uint8_t _sramfuncs[];
extern uint8_t _eramfuncs[];
#endif

__attribute__((weak)) extern uint8_t _sdma_nc_d2[];
__attribute__((weak)) extern uint8_t _edma_nc_d2[];
__attribute__((weak)) extern uint8_t _sdma_nc_d3[];
__attribute__((weak)) extern uint8_t _edma_nc_d3[];
__attribute__((weak)) extern uint8_t _sdtcm_bss[];
__attribute__((weak)) extern uint8_t _edtcm_bss[];
__attribute__((weak)) extern const uint8_t __os_dtb_start[];
__attribute__((weak)) extern const uint8_t __os_dtb_end[];
#ifdef CONFIG_TYPED_DRIVER_FRAMEWORK
extern const os_platform_boot_desc g_os_platform_boot_desc;
#endif

#ifdef CONFIG_ARCH_FPU
extern void arm_fpuconfig(void);
#endif
#ifdef CONFIG_ARMV7M_STACKCHECK
extern void arm_stack_check_init(void) noinstrument_function;
#endif
#if defined(CONFIG_STACK_COLORATION) && \
    defined(CONFIG_ARCH_INTERRUPTSTACK) && CONFIG_ARCH_INTERRUPTSTACK > 3
extern void arm_color_intstack(void);
#endif
#ifdef CONFIG_ARM_MPU_EARLY_RESET
extern void mpu_early_reset(void);
#else
#  define mpu_early_reset() do { } while (0)
#endif
#ifdef CONFIG_ARM_MPU_RESET
extern void mpu_reset(void);
#else
#  define mpu_reset() do { } while (0)
#endif
#ifdef CONFIG_ARMV7M_SYSTICK
extern struct timer_lowerhalf_s *systick_initialize(bool coreclk,
                                                    unsigned int freq,
                                                    int minor);
#endif
extern void irq_initialize(void);

static spinlock_t g_bus_clk_lock = SP_UNLOCKED;

const uintptr_t g_idle_topstack =
    (uintptr_t)_ebss + CONFIG_IDLETHREAD_STACKSIZE;

static uint32_t g_core_clock_hz;
static volatile bool g_systick_ready;
static uint32_t g_hal_tick_ms;
static uint32_t g_hal_last_cyccnt;
static uint32_t g_hal_cyc_rem;

static const uint8_t *g_stage0_dtb_blob;
static uint32_t g_stage0_dtb_max_bytes;
static uint32_t g_stage0_boot_flags;

static noinstrument_function void clear_range(uint8_t *start, uint8_t *end)
{
  volatile uint32_t *dst;
  if (start == NULL || end == NULL || end <= start)
    {
      return;
    }

  dst = (volatile uint32_t *)(uintptr_t)start;
  while (dst < (const volatile uint32_t *)(uintptr_t)end)
    {
      *dst++ = 0u;
    }
}

static noinstrument_function void copy_initialized_section(
    uint8_t *start, uint8_t *end, const uint32_t *load)
{
  volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)start;
  while (dst < (const volatile uint32_t *)(uintptr_t)end)
    {
      *dst++ = *load++;
    }
}

static void configure_dma_nc_mpu_regions(void)
{
  MPU_Region_InitTypeDef mpu_init = { 0 };

  /* D2 SRAM1 + SRAM2 [0x30000000, 0x30008000): 32 KB Normal Non-Cacheable
   * (TEX=001, C=0, B=0) so CPU unaligned accesses and memcpy never fault.
   */
  mpu_init.Enable           = MPU_REGION_ENABLE;
  mpu_init.Number           = MPU_REGION_NUMBER0;
  mpu_init.BaseAddress      = 0x30000000u;
  mpu_init.Size             = MPU_REGION_SIZE_32KB;
  mpu_init.SubRegionDisable = 0x00u;
  mpu_init.TypeExtField     = MPU_TEX_LEVEL1;
  mpu_init.AccessPermission = MPU_REGION_FULL_ACCESS;
  mpu_init.DisableExec      = MPU_INSTRUCTION_ACCESS_DISABLE;
  mpu_init.IsShareable      = MPU_ACCESS_SHAREABLE;
  mpu_init.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
  mpu_init.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
  HAL_MPU_ConfigRegion(&mpu_init);

  /* D3 SRAM4 [0x38000000, 0x38004000): 16 KB Normal Non-Cacheable for BDMA */
  mpu_init.Number      = MPU_REGION_NUMBER1;
  mpu_init.BaseAddress = 0x38000000u;
  mpu_init.Size        = MPU_REGION_SIZE_16KB;
  HAL_MPU_ConfigRegion(&mpu_init);
}

static const os_dtb_early_header *stage0_select_dtb(void)
{
#ifdef CONFIG_TYPED_DRIVER_FRAMEWORK
  uintptr_t dtb_start = (uintptr_t)__os_dtb_start;
  uintptr_t dtb_end   = (uintptr_t)__os_dtb_end;
  uint32_t part_flags = OS_BOOT_FLAG_FALLBACK_DTB;

  if (dtb_start != 0u && dtb_end > dtb_start)
    {
      uint32_t part_bytes = (uint32_t)(dtb_end - dtb_start);
      if (os_dtb_early_header_check(
              __os_dtb_start,
              part_bytes,
              g_os_platform_boot_desc.expected_fingerprint,
              &part_flags))
        {
          g_stage0_dtb_blob = __os_dtb_start;
          g_stage0_dtb_max_bytes = part_bytes;
          g_stage0_boot_flags = OS_BOOT_FLAG_NONE;
          return (const os_dtb_early_header *)(uintptr_t)__os_dtb_start;
        }
    }

  if (g_os_platform_boot_desc.default_dtb != NULL &&
      g_os_platform_boot_desc.default_dtb_size > 0u &&
      os_dtb_early_header_valid(
          g_os_platform_boot_desc.default_dtb,
          g_os_platform_boot_desc.default_dtb_size,
          g_os_platform_boot_desc.expected_fingerprint))
    {
      g_stage0_dtb_blob = g_os_platform_boot_desc.default_dtb;
      g_stage0_dtb_max_bytes = g_os_platform_boot_desc.default_dtb_size;
      g_stage0_boot_flags = part_flags | OS_BOOT_FLAG_FALLBACK_DTB;
      return (const os_dtb_early_header *)(uintptr_t)g_os_platform_boot_desc.default_dtb;
    }

  /* §6.3: Both partition DTB and embedded default DTB failed -> halt */
  for (;;)
    {
      __NOP();
    }
#else
  return NULL;
#endif
}

const uint8_t *stm32h7_stage0_dtb_blob(uint32_t *out_max_bytes,
                                       uint32_t *out_boot_flags)
{
  if (out_max_bytes != NULL)
    {
      *out_max_bytes = g_stage0_dtb_max_bytes;
    }
  if (out_boot_flags != NULL)
    {
      *out_boot_flags = g_stage0_boot_flags;
    }
  return g_stage0_dtb_blob;
}

static __attribute__((used, no_instrument_function)) void stm32h7_boot_c(void);

/* Common ARMv7-M start sets MSP. STM32H7 power supply commit must execute
 * without touching SRAM stack frames before entering C initialization.
 */
__attribute__((naked, no_instrument_function)) void __start(void)
{
  __asm__ volatile ("cpsid i\n"
                    "bl stm32h7_variant_supply_init\n"
                    "mov lr, #0\n"
                    "b stm32h7_boot_c");
}

static __attribute__((used, no_instrument_function)) void stm32h7_boot_c(void)
{
  const os_dtb_early_header *early_hdr;
  uint32_t irqn;

#ifdef CONFIG_ARMV7M_STACKCHECK
  __asm__ volatile ("sub r10, sp, %0" : :
                    "r"(CONFIG_IDLETHREAD_STACKSIZE - 64));
#endif

  /* Idempotently retire inherited caches/FPU across debugger soft-reset */
  if ((SCB->CCR & SCB_CCR_DC_Msk) != 0u)
    {
      SCB_DisableDCache();
    }

  if ((SCB->CCR & SCB_CCR_IC_Msk) != 0u)
    {
      SCB_DisableICache();
    }

#ifndef CONFIG_ARCH_FPU
  FPU->FPCCR &= ~(FPU_FPCCR_ASPEN_Msk | FPU_FPCCR_LSPEN_Msk |
                  FPU_FPCCR_LSPACT_Msk);
  __set_CONTROL(__get_CONTROL() & ~CONTROL_FPCA_Msk);
  SCB->CPACR &= ~(0x0fu << 20);
  __DSB();
  __ISB();
#endif

  HAL_MPU_Disable();
  mpu_early_reset();

  /* Enable D2 SRAM1/2 & D3 SRAM4 clocks before clearing Non-Cacheable BSS */
  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_D2SRAM1 |
                           LL_AHB2_GRP1_PERIPH_D2SRAM2);
  LL_AHB4_GRP1_EnableClock(LL_AHB4_GRP1_PERIPH_SRAM4);

  clear_range(_sbss, _ebss);
  clear_range(_sdma_nc_d2, _edma_nc_d2);
  clear_range(_sdma_nc_d3, _edma_nc_d3);

#if defined(CONFIG_STACK_COLORATION) && \
    defined(CONFIG_ARCH_INTERRUPTSTACK) && CONFIG_ARCH_INTERRUPTSTACK > 3
  arm_color_intstack();
#endif
  copy_initialized_section(_sdata, _edata, _sidata);
#ifdef CONFIG_ARCH_RAMFUNCS
  copy_initialized_section(_sramfuncs, _eramfuncs,
                           (const uint32_t *)(uintptr_t)_framfuncs);
#endif

  /* Enable Cortex-M7 DWT cycle counter so HAL_GetTick advances pre-OS */
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->LAR = 0xC5ACCE55u;
  DWT->CYCCNT = 0u;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  /* Retire inherited SysTick, pending core exceptions, and NVIC pending IRQs */
  SysTick->CTRL = 0u;
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;
  HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
  for (irqn = 0u; irqn < (uint32_t)(NR_IRQS - ARMV7M_IRQ_EXTINT); irqn++)
    {
      HAL_NVIC_DisableIRQ((IRQn_Type)irqn);
      HAL_NVIC_ClearPendingIRQ((IRQn_Type)irqn);
    }

#ifdef CONFIG_ARCH_FPU
  arm_fpuconfig();
  __DSB();
  __ISB();
#endif

  irq_initialize();
  HAL_NVIC_SetPriority(PendSV_IRQn,
                       (uint32_t)(NVIC_SYSH_PRIORITY_MIN >>
                                  (8u - __NVIC_PRIO_BITS)),
                       0u);
#ifdef CONFIG_ARMV7M_STACKCHECK
  arm_stack_check_init();
#endif

  /* §6.3 Stage 0: validate fixed 224-byte early header BEFORE PLL & Cache */
  early_hdr = stage0_select_dtb();
  g_core_clock_hz = stm32h7_variant_clock_init(early_hdr);

  mpu_reset();
  configure_dma_nc_mpu_regions();
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

#ifdef CONFIG_ARMV7M_ITCM
  SCB->ITCMCR = (SCB->ITCMCR & ~(SCB_ITCMCR_EN_Msk | SCB_ITCMCR_RMW_Msk |
                                 SCB_ITCMCR_RETEN_Msk)) |
                SCB_ITCMCR_EN_Msk | SCB_ITCMCR_RMW_Msk | SCB_ITCMCR_RETEN_Msk;
#else
  SCB->ITCMCR &= ~SCB_ITCMCR_EN_Msk;
#endif
  /* Keep Cortex-M7 128 KB DTCM enabled so .dtcm_bss / CPU-tight buffers work */
  SCB->DTCMCR = (SCB->DTCMCR & ~(SCB_DTCMCR_EN_Msk | SCB_DTCMCR_RMW_Msk |
                                 SCB_DTCMCR_RETEN_Msk)) |
                SCB_DTCMCR_EN_Msk | SCB_DTCMCR_RETEN_Msk;
  __DSB();
  __ISB();
  clear_range(_sdtcm_bss, _edtcm_bss);

  /* Disable FMC Bank1 before enabling I/D-Cache to prevent speculative stalls */
  if (!LL_AHB3_GRP1_IsEnabledClock(LL_AHB3_GRP1_PERIPH_FMC))
    {
      LL_AHB3_GRP1_EnableClock(LL_AHB3_GRP1_PERIPH_FMC);
      FMC_Bank1_R->BTCR[0] = 0x000030D2u;
      LL_AHB3_GRP1_DisableClock(LL_AHB3_GRP1_PERIPH_FMC);
    }
  else
    {
      FMC_Bank1_R->BTCR[0] = 0x000030D2u;
    }

#ifdef CONFIG_ARMV7M_ICACHE
  up_enable_icache();
#endif
#ifdef CONFIG_ARMV7M_DCACHE
#  ifdef CONFIG_ARMV7M_DCACHE_WRITETHROUGH
  SCB->CACR |= SCB_CACR_FORCEWT_Msk | SCB_CACR_SIWT_Msk;
#  else
  SCB->CACR &= ~(SCB_CACR_FORCEWT_Msk | SCB_CACR_SIWT_Msk);
#  endif
  __DSB();
  up_enable_dcache();
#endif

#ifdef CONFIG_OS_UART
  stm32h7_early_uart_init(early_hdr);
#endif

#ifdef CONFIG_ARCH_PERF_EVENTS
  up_perf_init((void *)(uintptr_t)g_core_clock_hz);
#endif
  nx_start();
}

/* LL bus clock helper: ST HAL has no parameterized runtime-mask bus clock gate API */
bool stm32h7_ll_bus_clock_control(uint8_t bus_group, uint32_t periph_mask,
                                  bool enable, bool pulse_reset)
{
  irqstate_t flags = spin_lock_irqsave(&g_bus_clk_lock);
  bool ok = true;

  switch (bus_group)
    {
      case STM32H7_LL_BUS_AHB1_GRP1:
        if (enable)      { LL_AHB1_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_AHB1_GRP1_ForceReset(periph_mask); LL_AHB1_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_AHB1_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_AHB2_GRP1:
        if (enable)      { LL_AHB2_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_AHB2_GRP1_ForceReset(periph_mask); LL_AHB2_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_AHB2_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_AHB3_GRP1:
        if (enable)      { LL_AHB3_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_AHB3_GRP1_ForceReset(periph_mask); LL_AHB3_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_AHB3_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_AHB4_GRP1:
        if (enable)      { LL_AHB4_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_AHB4_GRP1_ForceReset(periph_mask); LL_AHB4_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_AHB4_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_APB1_GRP1:
        if (enable)      { LL_APB1_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_APB1_GRP1_ForceReset(periph_mask); LL_APB1_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_APB1_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_APB1_GRP2:
        if (enable)      { LL_APB1_GRP2_EnableClock(periph_mask); }
        if (pulse_reset) { LL_APB1_GRP2_ForceReset(periph_mask); LL_APB1_GRP2_ReleaseReset(periph_mask); }
        if (!enable)     { LL_APB1_GRP2_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_APB2_GRP1:
        if (enable)      { LL_APB2_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_APB2_GRP1_ForceReset(periph_mask); LL_APB2_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_APB2_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_APB3_GRP1:
        if (enable)      { LL_APB3_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_APB3_GRP1_ForceReset(periph_mask); LL_APB3_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_APB3_GRP1_DisableClock(periph_mask); }
        break;
      case STM32H7_LL_BUS_APB4_GRP1:
        if (enable)      { LL_APB4_GRP1_EnableClock(periph_mask); }
        if (pulse_reset) { LL_APB4_GRP1_ForceReset(periph_mask); LL_APB4_GRP1_ReleaseReset(periph_mask); }
        if (!enable)     { LL_APB4_GRP1_DisableClock(periph_mask); }
        break;
      default:
        ok = false;
        break;
    }

  spin_unlock_irqrestore(&g_bus_clk_lock, flags);
  return ok;
}

static uint32_t hal_pll2_q_hz(void)
{
  PLL2_ClocksTypeDef pll2;
  if (!__HAL_RCC_GET_FLAG(RCC_FLAG_PLL2RDY))
    {
      return 0u;
    }

  HAL_RCCEx_GetPLL2ClockFreq(&pll2);
  return pll2.PLL2_Q_Frequency;
}

static uint32_t hal_pll3_q_hz(void)
{
  PLL3_ClocksTypeDef pll3;
  if (!__HAL_RCC_GET_FLAG(RCC_FLAG_PLL3RDY))
    {
      return 0u;
    }

  HAL_RCCEx_GetPLL3ClockFreq(&pll3);
  return pll3.PLL3_Q_Frequency;
}

static uint32_t hal_hsi_ker_hz(void)
{
  if (!__HAL_RCC_GET_FLAG(RCC_FLAG_HSIRDY))
    {
      return 0u;
    }

  if (__HAL_RCC_GET_FLAG(RCC_FLAG_HSIDIV) != 0u)
    {
      return (uint32_t)(HSI_VALUE >> (__HAL_RCC_GET_HSI_DIVIDER() >> 3u));
    }

  return (uint32_t)HSI_VALUE;
}

uint32_t stm32h7_periph_clock_hz(uint64_t hal_periph_clk)
{
  if (hal_periph_clk == RCC_PERIPHCLK_USART16)
    {
      switch (__HAL_RCC_GET_USART1_SOURCE())
        {
          case RCC_USART16CLKSOURCE_D2PCLK2:
            return HAL_RCC_GetPCLK2Freq();
          case RCC_USART16CLKSOURCE_PLL2:
            return hal_pll2_q_hz();
          case RCC_USART16CLKSOURCE_PLL3:
            return hal_pll3_q_hz();
          case RCC_USART16CLKSOURCE_HSI:
            return hal_hsi_ker_hz();
          case RCC_USART16CLKSOURCE_CSI:
            return __HAL_RCC_GET_FLAG(RCC_FLAG_CSIRDY) ?
                   (uint32_t)CSI_VALUE : 0u;
          case RCC_USART16CLKSOURCE_LSE:
            return __HAL_RCC_GET_FLAG(RCC_FLAG_LSERDY) ?
                   (uint32_t)LSE_VALUE : 0u;
          default:
            return 0u;
        }
    }

  if (hal_periph_clk == RCC_PERIPHCLK_USART234578)
    {
      switch (__HAL_RCC_GET_USART2_SOURCE())
        {
          case RCC_USART234578CLKSOURCE_D2PCLK1:
            return HAL_RCC_GetPCLK1Freq();
          case RCC_USART234578CLKSOURCE_PLL2:
            return hal_pll2_q_hz();
          case RCC_USART234578CLKSOURCE_PLL3:
            return hal_pll3_q_hz();
          case RCC_USART234578CLKSOURCE_HSI:
            return hal_hsi_ker_hz();
          case RCC_USART234578CLKSOURCE_CSI:
            return __HAL_RCC_GET_FLAG(RCC_FLAG_CSIRDY) ?
                   (uint32_t)CSI_VALUE : 0u;
          case RCC_USART234578CLKSOURCE_LSE:
            return __HAL_RCC_GET_FLAG(RCC_FLAG_LSERDY) ?
                   (uint32_t)LSE_VALUE : 0u;
          default:
            return 0u;
        }
    }

  if (hal_periph_clk == RCC_PERIPHCLK_LPUART1)
    {
      switch (__HAL_RCC_GET_LPUART1_SOURCE())
        {
          case RCC_LPUART1CLKSOURCE_D3PCLK1:
            return HAL_RCCEx_GetD3PCLK1Freq();
          case RCC_LPUART1CLKSOURCE_PLL2:
            return hal_pll2_q_hz();
          case RCC_LPUART1CLKSOURCE_PLL3:
            return hal_pll3_q_hz();
          case RCC_LPUART1CLKSOURCE_HSI:
            return hal_hsi_ker_hz();
          case RCC_LPUART1CLKSOURCE_CSI:
            return __HAL_RCC_GET_FLAG(RCC_FLAG_CSIRDY) ?
                   (uint32_t)CSI_VALUE : 0u;
          case RCC_LPUART1CLKSOURCE_LSE:
            return __HAL_RCC_GET_FLAG(RCC_FLAG_LSERDY) ?
                   (uint32_t)LSE_VALUE : 0u;
          default:
            return 0u;
        }
    }

  return HAL_RCCEx_GetPeriphCLKFreq(hal_periph_clk);
}

void up_timer_initialize(void)
{
#ifdef CONFIG_ARMV7M_SYSTICK
  up_timer_set_lowerhalf(systick_initialize(true, g_core_clock_hz, -1));
  g_systick_ready = true;
#endif
}

HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
  irqstate_t flags = up_irq_save();

  g_hal_last_cyccnt = DWT->CYCCNT;
  g_hal_cyc_rem = 0u;
  if (TickPriority < (1UL << __NVIC_PRIO_BITS))
    {
      uwTickPrio = TickPriority;
    }
  else
    {
      uwTickPrio = (uint32_t)(NVIC_SYSH_PRIORITY_DEFAULT >>
                              (8u - __NVIC_PRIO_BITS));
    }

  up_irq_restore(flags);
  return HAL_OK;
}

void HAL_SuspendTick(void)
{
}

void HAL_ResumeTick(void)
{
}

uint32_t HAL_GetTick(void)
{
  uint32_t primask = __get_PRIMASK();
  uint32_t basepri = __get_BASEPRI();
  irqstate_t flags;
  uint32_t cyc;
  uint32_t delta;
  uint32_t cpms;
  uint32_t tick_ms;
  uint64_t total;

  if (g_systick_ready && (primask & 1u) == 0u &&
      basepri == 0u && __get_IPSR() == 0u)
    {
      uint32_t os_ms = (uint32_t)TICK2MSEC(clock_systime_ticks());

      flags = up_irq_save();
      if ((int32_t)(os_ms - g_hal_tick_ms) > 0)
        {
          g_hal_tick_ms = os_ms;
        }

      g_hal_last_cyccnt = DWT->CYCCNT;
      g_hal_cyc_rem = 0u;
      tick_ms = g_hal_tick_ms;
      up_irq_restore(flags);
      return tick_ms;
    }

  flags = up_irq_save();
  cyc = DWT->CYCCNT;
  delta = cyc - g_hal_last_cyccnt;
  g_hal_last_cyccnt = cyc;
  cpms = SystemCoreClock >= 1000u ? (SystemCoreClock / 1000u) : 64000u;

  if (delta > 0u)
    {
      total = (uint64_t)g_hal_cyc_rem + delta;
      g_hal_tick_ms += (uint32_t)(total / cpms);
      g_hal_cyc_rem = (uint32_t)(total % cpms);
    }

  tick_ms = g_hal_tick_ms;
  up_irq_restore(flags);
  return tick_ms;
}
