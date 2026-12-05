/* STM32H7 shared TIM host driver (OS_FAMILY_NONE, Stage 20)
 *
 * Owns physical TIMx RCC gating, timebase (PSC/ARR/ARPE), shared spinlock,
 * open/run refcounting, glitch-free atomic channel start/stop, UDIS=1 atomic
 * period+CCR updates, and spurious-pulse-free TRGO update triggers for
 * downstream PWM and ADC_STREAM consumers.
 */
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/driver.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/types.h>
#include <arch/chip/stm32h7_tim.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_tim.h>

#define STM32H7_TIM_ARR_MAX_16BIT  UINT32_C(65534)
#define STM32H7_TIM_ARR_MAX_32BIT  UINT32_C(0xFFFFFFFE)
#define STM32H7_TIM_DUTY_PPM_MAX   UINT32_C(1000000)

#define TIM_RES(c) ((os_result){ (c), OS_DOMAIN_TIMER, 0u, 0u })

struct stm32h7_tim_host
{
  const os_device_desc *dev;
  TIM_TypeDef          *instance;
  spinlock_t            lock;
  uint32_t              instance_number;
  uint32_t              clk_hz;
  uint32_t              initial_psc;
  uint32_t              initial_arr;
  uint32_t              psc;
  uint32_t              arr;
  uint16_t              open_refcount;
  uint16_t              run_refcount;
  uint8_t               apb_bus;
  uint8_t               max_channels;
  bool                  is_32bit;
  bool                  has_bdtr;
  bool                  period_mutable;
  bool                  trgo_update;
  bool                  trgo_running;
  bool                  in_use;
};

_Static_assert(sizeof(stm32h7_tim_host) <= sizeof(stm32h7_tim_priv_storage),
               "stm32h7_tim_priv_storage too small");
_Static_assert(_Alignof(stm32h7_tim_host) <= _Alignof(stm32h7_tim_priv_storage),
               "stm32h7_tim_priv_storage alignment insufficient");

static TIM_TypeDef *tim_instance_for_number(uint32_t num)
{
  switch (num)
    {
#ifdef TIM1
      case 1u:  return TIM1;
#endif
#ifdef TIM2
      case 2u:  return TIM2;
#endif
#ifdef TIM3
      case 3u:  return TIM3;
#endif
#ifdef TIM4
      case 4u:  return TIM4;
#endif
#ifdef TIM5
      case 5u:  return TIM5;
#endif
#ifdef TIM6
      case 6u:  return TIM6;
#endif
#ifdef TIM7
      case 7u:  return TIM7;
#endif
#ifdef TIM8
      case 8u:  return TIM8;
#endif
#ifdef TIM12
      case 12u: return TIM12;
#endif
#ifdef TIM13
      case 13u: return TIM13;
#endif
#ifdef TIM14
      case 14u: return TIM14;
#endif
#ifdef TIM15
      case 15u: return TIM15;
#endif
#ifdef TIM16
      case 16u: return TIM16;
#endif
#ifdef TIM17
      case 17u: return TIM17;
#endif
#ifdef TIM23
      case 23u: return TIM23;
#endif
#ifdef TIM24
      case 24u: return TIM24;
#endif
      default:  return NULL;
    }
}

static uint8_t tim_channels_for_instance(uint32_t num)
{
  switch (num)
    {
      case 1u:
      case 2u:
      case 3u:
      case 4u:
      case 5u:
      case 8u:
      case 23u:
      case 24u:
        return 4u;
      case 12u:
      case 15u:
        return 2u;
      case 13u:
      case 14u:
      case 16u:
      case 17u:
        return 1u;
      case 6u:
      case 7u:
      default:
        return 0u;
    }
}

static uint32_t tim_ll_channel(uint8_t channel)
{
  switch (channel)
    {
      case 1u: return LL_TIM_CHANNEL_CH1;
      case 2u: return LL_TIM_CHANNEL_CH2;
      case 3u: return LL_TIM_CHANNEL_CH3;
      case 4u: return LL_TIM_CHANNEL_CH4;
      default: return 0u;
    }
}

static void tim_write_ccr_locked(TIM_TypeDef *inst, uint8_t channel, uint32_t ccr)
{
  switch (channel)
    {
      case 1u:
        LL_TIM_OC_SetCompareCH1(inst, ccr);
        break;
      case 2u:
        LL_TIM_OC_SetCompareCH2(inst, ccr);
        break;
      case 3u:
        LL_TIM_OC_SetCompareCH3(inst, ccr);
        break;
      case 4u:
        LL_TIM_OC_SetCompareCH4(inst, ccr);
        break;
      default:
        break;
    }
}

static bool tim_ticks_from_ns(uint32_t clk_hz, uint64_t ns, uint64_t *out_ticks)
{
  uint64_t sec;
  uint64_t rem_ns;
  uint64_t sub_ticks;

  if (clk_hz == 0u || out_ticks == NULL)
    {
      return false;
    }

  sec = ns / UINT64_C(1000000000);
  rem_ns = ns % UINT64_C(1000000000);
  sub_ticks = (rem_ns * (uint64_t)clk_hz + UINT64_C(500000000)) /
              UINT64_C(1000000000);

  if (sec > (UINT64_MAX - sub_ticks) / (uint64_t)clk_hz)
    {
      return false;
    }

  *out_ticks = sec * (uint64_t)clk_hz + sub_ticks;
  return true;
}

static uint32_t tim_ccr_from_duty_ppm(uint32_t arr, uint32_t duty_ppm)
{
  uint64_t steps;
  uint64_t ccr;

  if (duty_ppm == 0u)
    {
      return 0u;
    }

  if (duty_ppm >= STM32H7_TIM_DUTY_PPM_MAX)
    {
      return arr + 1u;
    }

  steps = (uint64_t)arr + 1u;
  ccr = (steps * (uint64_t)duty_ppm + UINT64_C(500000)) /
        UINT64_C(1000000);
  if (ccr > steps)
    {
      ccr = steps;
    }

  return (uint32_t)ccr;
}

static void tim_init_timebase_hw(stm32h7_tim_host *tim, uint32_t psc, uint32_t arr)
{
  TIM_TypeDef *inst = tim->instance;

  LL_TIM_DisableCounter(inst);
  if (tim->has_bdtr)
    {
      LL_TIM_DisableAllOutputs(inst);
    }

  /* Keep MMS=RESET while initializing and pulsing EGR.UG so zero spurious
   * TRGO pulses are ever emitted before CEN=1.
   */
  if (IS_TIM_MASTER_INSTANCE(inst))
    {
      LL_TIM_SetTriggerOutput(inst, LL_TIM_TRGO_RESET);
    }

  if (IS_TIM_COUNTER_MODE_SELECT_INSTANCE(inst))
    {
      LL_TIM_SetCounterMode(inst, LL_TIM_COUNTERMODE_UP);
    }

  if (IS_TIM_CLOCK_DIVISION_INSTANCE(inst))
    {
      LL_TIM_SetClockDivision(inst, LL_TIM_CLOCKDIVISION_DIV1);
    }

  if (IS_TIM_REPETITION_COUNTER_INSTANCE(inst))
    {
      LL_TIM_SetRepetitionCounter(inst, 0u);
    }

  LL_TIM_EnableARRPreload(inst);
  LL_TIM_SetPrescaler(inst, psc);
  LL_TIM_SetAutoReload(inst, arr);
  LL_TIM_SetCounter(inst, 0u);

  LL_TIM_GenerateEvent_UPDATE(inst);
  LL_TIM_ClearFlag_UPDATE(inst);
}

static void tim_clamp_channel_locked(stm32h7_tim_host *tim,
                                     uint8_t channel,
                                     bool active_low,
                                     bool idle_high)
{
  TIM_TypeDef *inst = tim->instance;
  uint32_t ll_ch = tim_ll_channel(channel);
  uint32_t forced_mode;

  /* OCx = OCxREF XOR CCxP when CCxE = 1.
   * Pick FORCED_ACTIVE (OCxREF=1) or FORCED_INACTIVE (OCxREF=0) so the
   * physical pin is deterministically driven to idle_high without floating.
   */
  forced_mode = (idle_high != active_low) ? LL_TIM_OCMODE_FORCED_ACTIVE
                                          : LL_TIM_OCMODE_FORCED_INACTIVE;

  LL_TIM_OC_SetPolarity(inst, ll_ch,
                        active_low ? LL_TIM_OCPOLARITY_LOW
                                   : LL_TIM_OCPOLARITY_HIGH);
  if (tim->has_bdtr)
    {
      /* Keep OSSI=1 and OISx matching idle_high so MOE=0 also actively clamps */
      LL_TIM_OC_SetIdleState(inst, ll_ch,
                             idle_high ? LL_TIM_OCIDLESTATE_HIGH
                                       : LL_TIM_OCIDLESTATE_LOW);
      LL_TIM_SetOffStates(inst, LL_TIM_OSSI_ENABLE, LL_TIM_OSSR_DISABLE);
    }

  LL_TIM_OC_SetMode(inst, ll_ch, forced_mode);
  LL_TIM_CC_EnableChannel(inst, ll_ch);
}

static os_result tim_open_ref_locked(stm32h7_tim_host *tim)
{
  os_result res;

  if (tim->open_refcount == UINT16_MAX)
    {
      return TIM_RES(OS_BUSY);
    }

  if (tim->open_refcount == 0u)
    {
      res = os_device_clock_enable(tim->dev);
      if (res.code != OS_OK)
        {
          return res;
        }

      tim->psc = tim->initial_psc;
      tim->arr = tim->initial_arr;
      tim->run_refcount = 0u;
      tim->trgo_running = false;
      tim_init_timebase_hw(tim, tim->psc, tim->arr);
    }

  tim->open_refcount++;
  return OS_RESULT_OK;
}

static void tim_close_ref_locked(stm32h7_tim_host *tim)
{
  if (tim->open_refcount > 0u)
    {
      tim->open_refcount--;
      if (tim->open_refcount == 0u)
        {
          tim->run_refcount = 0u;
          tim->trgo_running = false;
          if (IS_TIM_MASTER_INSTANCE(tim->instance))
            {
              LL_TIM_SetTriggerOutput(tim->instance, LL_TIM_TRGO_RESET);
            }
          if (tim->has_bdtr)
            {
              LL_TIM_DisableAllOutputs(tim->instance);
            }
          LL_TIM_DisableCounter(tim->instance);
          (void)os_device_clock_disable(tim->dev);
        }
    }
}

static os_result tim_start_ref_locked(stm32h7_tim_host *tim, bool enable_trgo)
{
  TIM_TypeDef *inst = tim->instance;

  if (tim->open_refcount == 0u)
    {
      return TIM_RES(OS_UNAVAILABLE);
    }

  if (tim->run_refcount == UINT16_MAX)
    {
      return TIM_RES(OS_BUSY);
    }

  if (tim->run_refcount == 0u)
    {
      /* Keep MMS=RESET across EGR.UG so UG never emits a spurious TRGO pulse */
      if (IS_TIM_MASTER_INSTANCE(inst))
        {
          LL_TIM_SetTriggerOutput(inst, LL_TIM_TRGO_RESET);
        }

      LL_TIM_GenerateEvent_UPDATE(inst);
      LL_TIM_ClearFlag_UPDATE(inst);

      if (enable_trgo && IS_TIM_MASTER_INSTANCE(inst))
        {
          LL_TIM_SetTriggerOutput(inst, LL_TIM_TRGO_UPDATE);
        }

      LL_TIM_EnableCounter(inst);
      if (tim->has_bdtr)
        {
          LL_TIM_EnableAllOutputs(inst);
        }
    }
  else if (enable_trgo && IS_TIM_MASTER_INSTANCE(inst))
    {
      LL_TIM_SetTriggerOutput(inst, LL_TIM_TRGO_UPDATE);
    }

  tim->run_refcount++;
  return OS_RESULT_OK;
}

static void tim_stop_ref_locked(stm32h7_tim_host *tim)
{
  if (tim->run_refcount > 0u)
    {
      tim->run_refcount--;
      if (tim->run_refcount == 0u && tim->open_refcount > 0u)
        {
          if (tim->has_bdtr)
            {
              LL_TIM_DisableAllOutputs(tim->instance);
            }
          LL_TIM_DisableCounter(tim->instance);
        }
    }
}

stm32h7_tim_host *stm32h7_tim_find_by_device(const os_device_desc *dev)
{
  stm32h7_tim_host *tim;

  if (dev == NULL ||
      dev->driver != &stm32h7_tim_driver ||
      dev->drv_priv == 0u)
    {
      return NULL;
    }

  tim = (stm32h7_tim_host *)dev->drv_priv;
  if (!tim->in_use || tim->dev != dev)
    {
      return NULL;
    }

  return tim;
}

uint32_t stm32h7_tim_get_clk_hz(const stm32h7_tim_host *tim)
{
  return tim != NULL ? tim->clk_hz : 0u;
}

uint32_t stm32h7_tim_get_instance_number(const stm32h7_tim_host *tim)
{
  return tim != NULL ? tim->instance_number : 0u;
}

bool stm32h7_tim_is_period_mutable(const stm32h7_tim_host *tim)
{
  return tim != NULL && tim->period_mutable;
}

bool stm32h7_tim_has_bdtr(const stm32h7_tim_host *tim)
{
  return tim != NULL && tim->has_bdtr;
}

bool stm32h7_tim_is_32bit(const stm32h7_tim_host *tim)
{
  return tim != NULL && tim->is_32bit;
}

bool stm32h7_tim_is_trgo_update(const stm32h7_tim_host *tim)
{
  return tim != NULL && tim->trgo_update;
}

uint8_t stm32h7_tim_max_channels(const stm32h7_tim_host *tim)
{
  return tim != NULL ? tim->max_channels : 0u;
}

os_result stm32h7_tim_open_ref(stm32h7_tim_host *tim)
{
  irqstate_t flags;
  os_result res;

  if (tim == NULL || !tim->in_use || tim->dev == NULL || tim->instance == NULL)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  res = tim_open_ref_locked(tim);
  spin_unlock_irqrestore(&tim->lock, flags);
  return res;
}

os_result stm32h7_tim_close_ref(stm32h7_tim_host *tim)
{
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->dev == NULL || tim->instance == NULL)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  tim_close_ref_locked(tim);
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_start_ref(stm32h7_tim_host *tim)
{
  irqstate_t flags;
  os_result res;

  if (tim == NULL || !tim->in_use || tim->instance == NULL)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  res = tim_start_ref_locked(tim, tim->trgo_running);
  spin_unlock_irqrestore(&tim->lock, flags);
  return res;
}

os_result stm32h7_tim_stop_ref(stm32h7_tim_host *tim)
{
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  tim_stop_ref_locked(tim);
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_channel_start_pwm(stm32h7_tim_host *tim,
                                        uint8_t channel,
                                        uint32_t ccr,
                                        bool active_low,
                                        bool idle_high)
{
  TIM_TypeDef *inst;
  uint32_t ll_ch;
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL ||
      channel < 1u || channel > tim->max_channels)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  inst = tim->instance;
  ll_ch = tim_ll_channel(channel);
  flags = spin_lock_irqsave(&tim->lock);
  if (tim->open_refcount == 0u)
    {
      spin_unlock_irqrestore(&tim->lock, flags);
      return TIM_RES(OS_UNAVAILABLE);
    }

  if (tim->run_refcount == UINT16_MAX)
    {
      spin_unlock_irqrestore(&tim->lock, flags);
      return TIM_RES(OS_BUSY);
    }

  /* Ensure channel stays in deterministic FORCED_* clamp while latching CCR */
  tim_clamp_channel_locked(tim, channel, active_low, idle_high);

  if (tim->run_refcount == 0u)
    {
      /* Counter stopped: latch PSC/ARR/CCR into shadow registers and clear
       * CNT=0 via EGR.UG BEFORE switching OCxM to PWM1 (zero start glitch).
       */
      LL_TIM_OC_EnablePreload(inst, ll_ch);
      tim_write_ccr_locked(inst, channel, ccr);
      if (IS_TIM_MASTER_INSTANCE(inst))
        {
          LL_TIM_SetTriggerOutput(inst, LL_TIM_TRGO_RESET);
        }
      LL_TIM_GenerateEvent_UPDATE(inst);
      LL_TIM_ClearFlag_UPDATE(inst);

      LL_TIM_OC_SetMode(inst, ll_ch, LL_TIM_OCMODE_PWM1);
      LL_TIM_CC_EnableChannel(inst, ll_ch);

      if (tim->trgo_running && IS_TIM_MASTER_INSTANCE(inst))
        {
          LL_TIM_SetTriggerOutput(inst, LL_TIM_TRGO_UPDATE);
        }

      LL_TIM_EnableCounter(inst);
      if (tim->has_bdtr)
        {
          LL_TIM_EnableAllOutputs(inst);
        }
    }
  else
    {
      /* Sibling channel already running on shared Fixed TIM: do NOT pulse UG.
       * Briefly bypass OCxPE while still clamped in FORCED_* so the target
       * CCR lands in the active shadow register immediately, then re-enable
       * OCxPE and switch to PWM1 cleanly with zero stale-shadow glitch.
       */
      LL_TIM_OC_DisablePreload(inst, ll_ch);
      tim_write_ccr_locked(inst, channel, ccr);
      LL_TIM_OC_EnablePreload(inst, ll_ch);

      LL_TIM_OC_SetMode(inst, ll_ch, LL_TIM_OCMODE_PWM1);
      LL_TIM_CC_EnableChannel(inst, ll_ch);
    }

  tim->run_refcount++;
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_channel_stop_pwm(stm32h7_tim_host *tim,
                                       uint8_t channel,
                                       bool active_low,
                                       bool idle_high)
{
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL ||
      channel < 1u || channel > tim->max_channels)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  if (tim->open_refcount > 0u)
    {
      tim_clamp_channel_locked(tim, channel, active_low, idle_high);
    }
  tim_stop_ref_locked(tim);
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_channel_clamp_idle(stm32h7_tim_host *tim,
                                         uint8_t channel,
                                         bool active_low,
                                         bool idle_high)
{
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL ||
      channel < 1u || channel > tim->max_channels)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  if (tim->open_refcount > 0u)
    {
      tim_clamp_channel_locked(tim, channel, active_low, idle_high);
    }
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_set_ccr(stm32h7_tim_host *tim,
                              uint8_t channel,
                              uint32_t ccr)
{
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL ||
      channel < 1u || channel > tim->max_channels)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  flags = spin_lock_irqsave(&tim->lock);
  if (tim->open_refcount == 0u)
    {
      spin_unlock_irqrestore(&tim->lock, flags);
      return TIM_RES(OS_UNAVAILABLE);
    }

  tim_write_ccr_locked(tim->instance, channel, ccr);
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_set_period_and_ccr(stm32h7_tim_host *tim,
                                         uint8_t channel,
                                         uint64_t period_ns,
                                         uint32_t duty_ppm,
                                         bool use_pulse_ns,
                                         uint64_t pulse_ns,
                                         uint32_t *out_ccr)
{
  uint32_t clk_hz;
  uint64_t total_ticks = 0u;
  uint64_t arr_max;
  uint64_t arr_plus1_max;
  uint64_t min_div;
  uint64_t arr_plus1;
  uint32_t psc;
  uint32_t arr;
  uint32_t ccr;
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL ||
      channel < 1u || channel > tim->max_channels || period_ns == 0u)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  if (!tim->period_mutable)
    {
      return TIM_RES(OS_PERMISSION_DENIED);
    }

  if (!use_pulse_ns && duty_ppm > STM32H7_TIM_DUTY_PPM_MAX)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  if (use_pulse_ns && pulse_ns > period_ns)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  /* Solve (PSC, ARR, CCR) purely in 64-bit integer math outside spinlock */
  clk_hz = tim->clk_hz;
  if (!tim_ticks_from_ns(clk_hz, period_ns, &total_ticks) || total_ticks < 2u)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  arr_max = tim->is_32bit ? (uint64_t)STM32H7_TIM_ARR_MAX_32BIT
                          : (uint64_t)STM32H7_TIM_ARR_MAX_16BIT;
  arr_plus1_max = arr_max + 1u;

  /* Exact upper-bound guard prevents (total_ticks + arr_max) wraparound */
  if (total_ticks > UINT64_C(65536) * arr_plus1_max)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  min_div = (total_ticks + arr_max) / arr_plus1_max;
  if (min_div == 0u)
    {
      min_div = 1u;
    }

  if (min_div > UINT64_C(65536))
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  psc = (uint32_t)(min_div - 1u);
  arr_plus1 = (total_ticks + (min_div / 2u)) / min_div;
  if (arr_plus1 < 2u)
    {
      arr_plus1 = 2u;
    }
  if (arr_plus1 > arr_plus1_max)
    {
      arr_plus1 = arr_plus1_max;
    }

  arr = (uint32_t)(arr_plus1 - 1u);

  if (use_pulse_ns)
    {
      uint64_t pulse_ticks = 0u;
      uint64_t period_ticks = (uint64_t)(psc + 1u) * arr_plus1;

      if (!tim_ticks_from_ns(clk_hz, pulse_ns, &pulse_ticks))
        {
          return TIM_RES(OS_INVALID_ARGUMENT);
        }

      if (pulse_ticks >= period_ticks)
        {
          ccr = arr + 1u;
        }
      else
        {
          uint64_t c = (pulse_ticks + ((uint64_t)(psc + 1u) / 2u)) /
                       (uint64_t)(psc + 1u);
          if (c > arr_plus1)
            {
              c = arr_plus1;
            }
          ccr = (uint32_t)c;
        }
    }
  else
    {
      ccr = tim_ccr_from_duty_ppm(arr, duty_ppm);
    }

  /* Atomic shadow-register update inside UDIS=1 window */
  flags = spin_lock_irqsave(&tim->lock);
  if (tim->open_refcount == 0u)
    {
      spin_unlock_irqrestore(&tim->lock, flags);
      return TIM_RES(OS_UNAVAILABLE);
    }

  LL_TIM_DisableUpdateEvent(tim->instance);
  LL_TIM_SetPrescaler(tim->instance, psc);
  LL_TIM_SetAutoReload(tim->instance, arr);
  tim_write_ccr_locked(tim->instance, channel, ccr);
  LL_TIM_EnableUpdateEvent(tim->instance);

  if (!LL_TIM_IsEnabledCounter(tim->instance))
    {
      if (IS_TIM_MASTER_INSTANCE(tim->instance))
        {
          LL_TIM_SetTriggerOutput(tim->instance, LL_TIM_TRGO_RESET);
        }
      LL_TIM_GenerateEvent_UPDATE(tim->instance);
      LL_TIM_ClearFlag_UPDATE(tim->instance);
    }

  tim->psc = psc;
  tim->arr = arr;
  spin_unlock_irqrestore(&tim->lock, flags);

  if (out_ccr != NULL)
    {
      *out_ccr = ccr;
    }

  return OS_RESULT_OK;
}

os_result stm32h7_tim_get_timing(const stm32h7_tim_host *tim,
                                 uint32_t *out_clk_hz,
                                 uint32_t *out_psc,
                                 uint32_t *out_arr)
{
  stm32h7_tim_host *mut;
  irqstate_t flags;

  if (tim == NULL || !tim->in_use)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  mut = (stm32h7_tim_host *)(uintptr_t)tim;
  flags = spin_lock_irqsave(&mut->lock);
  if (out_clk_hz != NULL)
    {
      *out_clk_hz = mut->clk_hz;
    }
  if (out_psc != NULL)
    {
      *out_psc = mut->psc;
    }
  if (out_arr != NULL)
    {
      *out_arr = mut->arr;
    }
  spin_unlock_irqrestore(&mut->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_trgo_start(stm32h7_tim_host *tim)
{
  irqstate_t flags;
  os_result res;

  if (tim == NULL || !tim->in_use || tim->instance == NULL)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  if (!tim->trgo_update || !IS_TIM_MASTER_INSTANCE(tim->instance))
    {
      return TIM_RES(OS_PERMISSION_DENIED);
    }

  /* Single-lock atomic transition: open_ref -> UG(MMS=RESET) -> MMS=UPDATE -> CEN */
  flags = spin_lock_irqsave(&tim->lock);
  if (tim->trgo_running)
    {
      spin_unlock_irqrestore(&tim->lock, flags);
      return OS_RESULT_OK;
    }

  res = tim_open_ref_locked(tim);
  if (res.code != OS_OK)
    {
      spin_unlock_irqrestore(&tim->lock, flags);
      return res;
    }

  res = tim_start_ref_locked(tim, true);
  if (res.code != OS_OK)
    {
      tim_close_ref_locked(tim);
      spin_unlock_irqrestore(&tim->lock, flags);
      return res;
    }

  tim->trgo_running = true;
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

os_result stm32h7_tim_trgo_stop(stm32h7_tim_host *tim)
{
  irqstate_t flags;

  if (tim == NULL || !tim->in_use || tim->instance == NULL)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  /* Single-lock atomic stop: clear MMS=RESET -> stop_ref -> close_ref */
  flags = spin_lock_irqsave(&tim->lock);
  if (tim->trgo_running)
    {
      tim->trgo_running = false;
      if (IS_TIM_MASTER_INSTANCE(tim->instance))
        {
          LL_TIM_SetTriggerOutput(tim->instance, LL_TIM_TRGO_RESET);
        }
      tim_stop_ref_locked(tim);
      tim_close_ref_locked(tim);
    }
  spin_unlock_irqrestore(&tim->lock, flags);
  return OS_RESULT_OK;
}

static os_result stm32h7_tim_driver_probe(
    const os_device_desc *dev,
    const struct stm32h7_tim_driver_config *cfg)
{
  stm32h7_tim_host *slot;
  TIM_TypeDef *expected_inst;
  uint32_t clk_hz;
  uint32_t arr_max;
  bool hw_is_32bit;
  bool hw_has_bdtr;

  if (dev == NULL || cfg == NULL || cfg->instance == NULL ||
      (cfg->apb_bus != 1u && cfg->apb_bus != 2u) ||
      cfg->initial_period_ns == 0u ||
      cfg->initial_psc > UINT32_C(65535))
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  if (dev->drv_priv == 0u)
    {
      return TIM_RES(OS_UNAVAILABLE);
    }

  /* Verify DTB instance pointer matches instance_number & CMSIS capabilities */
  expected_inst = tim_instance_for_number(cfg->instance_number);
  if (expected_inst == NULL || cfg->instance != expected_inst)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  hw_is_32bit = IS_TIM_32B_COUNTER_INSTANCE(cfg->instance) ? true : false;
  hw_has_bdtr = IS_TIM_BREAK_INSTANCE(cfg->instance) ? true : false;
  if (cfg->is_32bit != hw_is_32bit || cfg->has_bdtr != hw_has_bdtr)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  if (cfg->trgo_update &&
      (!IS_TIM_MASTER_INSTANCE(cfg->instance) || cfg->period_mutable))
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  arr_max = cfg->is_32bit ? STM32H7_TIM_ARR_MAX_32BIT
                          : STM32H7_TIM_ARR_MAX_16BIT;
  if (cfg->initial_arr == 0u || cfg->initial_arr > arr_max)
    {
      return TIM_RES(OS_INVALID_ARGUMENT);
    }

  clk_hz = stm32h7_tim_clock_hz(cfg->apb_bus);
  if (clk_hz == 0u)
    {
      return TIM_RES(OS_UNAVAILABLE);
    }

  slot = (stm32h7_tim_host *)dev->drv_priv;
  slot->in_use          = true;
  slot->lock            = SP_UNLOCKED;
  slot->dev             = dev;
  slot->instance        = cfg->instance;
  slot->instance_number = cfg->instance_number;
  slot->clk_hz          = clk_hz;
  slot->initial_psc     = cfg->initial_psc;
  slot->initial_arr     = cfg->initial_arr;
  slot->psc             = cfg->initial_psc;
  slot->arr             = cfg->initial_arr;
  slot->open_refcount   = 0u;
  slot->run_refcount    = 0u;
  slot->apb_bus         = cfg->apb_bus;
  slot->max_channels    = tim_channels_for_instance(cfg->instance_number);
  slot->is_32bit        = cfg->is_32bit;
  slot->has_bdtr        = cfg->has_bdtr;
  slot->period_mutable  = cfg->period_mutable;
  slot->trgo_update     = cfg->trgo_update;
  slot->trgo_running    = false;

  /* boot.c enabled the TIM clock before probe; reset timer safely then park
   * clock until open_refcount transitions 0 -> 1.
   */
  tim_init_timebase_hw(slot, slot->initial_psc, slot->initial_arr);
  (void)os_device_clock_disable(dev);
  return OS_RESULT_OK;
}

OS_DRIVER_WITH_PRIV(stm32h7_tim_driver,
                    struct stm32h7_tim_driver_config,
                    stm32h7_tim_priv_storage,
                    stm32h7_tim_driver_probe);
