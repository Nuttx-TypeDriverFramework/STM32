/* STM32H7 family reset entry, C runtime setup, HAL timebase, and SysTick */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/cache.h>
#include <nuttx/clock.h>
#include <nuttx/init.h>
#include <nuttx/irq.h>
#include <nuttx/timers/arch_timer.h>
#include <arch/chip/irq.h>
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/stm32h7_variant.h>
#include <generated/typed/stm32h7_config.h>

#include <nuttx/spinlock.h>
#include <stdbool.h>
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
#ifdef CONFIG_DEBUG_FEATURES
extern void arm_lowputc(char ch);
#  define boot_trace_putc(c) arm_lowputc(c)
#else
#  define boot_trace_putc(c) do { } while (0)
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

static noinstrument_function void clear_bss(void)
{
  volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)_sbss;
  while (dst < (const volatile uint32_t *)(uintptr_t)_ebss)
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
  clear_bss();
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
  for (irqn = 0u; irqn < (uint32_t)DT_STM32H7_EXT_IRQ_COUNT; irqn++)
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
  /* arm_nvic.c initializes PendSV to NVIC_SYSH_PRIORITY_DEFAULT (0x80 = prio 8);
   * lower PendSV to minimum preempt priority (0xf0 = prio 15) so prio 9..15
   * ISRs never get preempted mid-handler by PendSV (Cortex-M7 INVPC fault).
   */
  HAL_NVIC_SetPriority(PendSV_IRQn,
                       (uint32_t)(NVIC_SYSH_PRIORITY_MIN >>
                                  (8u - __NVIC_PRIO_BITS)),
                       0u);
#ifdef CONFIG_ARMV7M_STACKCHECK
  arm_stack_check_init();
#endif

  g_core_clock_hz = stm32h7_variant_clock_init();
  stm32h7_early_uart_init();

  mpu_reset();
#ifdef CONFIG_ARM_MPU
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
#endif

  /* STM32H7 INITITCMEN/INITDTCMEN reset high; align TCMCR with CONFIG_ARMV7M_*TCM */
#ifdef CONFIG_ARMV7M_ITCM
  SCB->ITCMCR = (SCB->ITCMCR & ~(SCB_ITCMCR_EN_Msk | SCB_ITCMCR_RMW_Msk |
                                 SCB_ITCMCR_RETEN_Msk)) |
                SCB_ITCMCR_EN_Msk | SCB_ITCMCR_RMW_Msk | SCB_ITCMCR_RETEN_Msk;
#else
  SCB->ITCMCR &= ~SCB_ITCMCR_EN_Msk;
#endif
#ifdef CONFIG_ARMV7M_DTCM
  /* STM32H7 DTCM has dual 32-bit ports with native byte writes; never set RMW */
  SCB->DTCMCR = (SCB->DTCMCR & ~(SCB_DTCMCR_EN_Msk | SCB_DTCMCR_RMW_Msk |
                                 SCB_DTCMCR_RETEN_Msk)) |
                SCB_DTCMCR_EN_Msk | SCB_DTCMCR_RETEN_Msk;
#else
  SCB->DTCMCR &= ~SCB_DTCMCR_EN_Msk;
#endif
  __DSB();
  __ISB();

  /* Per ST SystemInit (system_stm32h7xx.c): FMC Bank1 resets with MBKEN=1;
   * disable it before enabling I/D-Cache so speculative Cortex-M7 linefills to
   * 0x60000000 cannot stall AXI / FMC.
   */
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

  boot_trace_putc('A');
#ifdef CONFIG_ARMV7M_ICACHE
  up_enable_icache();
#endif
  boot_trace_putc('B');
#ifdef CONFIG_ARMV7M_DCACHE
#  ifdef CONFIG_ARMV7M_DCACHE_WRITETHROUGH
  SCB->CACR |= SCB_CACR_FORCEWT_Msk | SCB_CACR_SIWT_Msk;
#  else
  SCB->CACR &= ~(SCB_CACR_FORCEWT_Msk | SCB_CACR_SIWT_Msk);
#  endif
  __DSB();
  up_enable_dcache();
#endif
  boot_trace_putc('C');
#ifdef CONFIG_ARCH_PERF_EVENTS
  up_perf_init((void *)(uintptr_t)g_core_clock_hz);
#endif
  boot_trace_putc('D');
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

/* ST's HAL_RCCEx_GetPeriphCLKFreq omits USART1..10 & LPUART1 (returns 0);
 * mirror ST's official UART_SetConfig clock-source evaluation here.
 */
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

  /* Pre-OS HAL timeouts use DWT->CYCCNT in HAL_GetTick(), and post-OS SysTick
   * is owned exclusively by NuttX up_timer_initialize(). Never arm SysTick here.
   */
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

/* Deterministic HAL millisecond timebase across pre-OS boot, masked-IRQ
 * critical sections (e.g. HAL_UART_Init), and normal post-OS execution.
 */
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
