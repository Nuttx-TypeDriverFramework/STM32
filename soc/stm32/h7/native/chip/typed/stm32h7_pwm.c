/* STM32H7 single-channel typed PWM driver (OS_FAMILY_PWM, Stage 30)
 *
 * Binds to its parent Stm32H7Tim host (Stage 20) via dev->parent. Pure
 * non-blocking LL register control with zero interrupts, glitch-free 100%
 * duty (CCR = ARR + 1), UDIS=1 atomic period updates, and active-clamp idle.
 */
#include <nuttx/config.h>
#include <nuttx/spinlock.h>
#include <nuttx/typed/backend/pwm.h>
#include <nuttx/typed/driver.h>
#include <nuttx/typed/platform.h>
#include <nuttx/typed/pwm.h>
#include <nuttx/typed/types.h>
#include <arch/chip/stm32h7_pwm.h>
#include <arch/chip/stm32h7_tim.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PWM_DRV_RES(c) ((os_result){ (c), OS_DOMAIN_PWM, 0u, 0u })

typedef struct stm32h7_pwm_hw
{
  os_pwm_backend         base;
  stm32h7_tim_host      *tim;
  os_pwm_dev            *pwm_dev;
  os_pwm_family_config_t cfg;
  uint32_t               tim_instance_number;
  uint32_t               ccr;
  uint8_t                channel;
  bool                   opened;
  bool                   running;
  bool                   in_use;
} stm32h7_pwm_hw;

_Static_assert(sizeof(stm32h7_pwm_hw) <= sizeof(stm32h7_pwm_priv_storage),
               "stm32h7_pwm_priv_storage too small");
_Static_assert(_Alignof(stm32h7_pwm_hw) <= _Alignof(stm32h7_pwm_priv_storage),
               "stm32h7_pwm_priv_storage alignment insufficient");

static uint64_t pwm_ns_from_ticks(uint32_t clk_hz, uint64_t ticks)
{
  uint64_t sec;
  uint64_t rem;
  uint64_t sub_ns;

  if (clk_hz == 0u)
    {
      return 0u;
    }

  sec = ticks / (uint64_t)clk_hz;
  rem = ticks % (uint64_t)clk_hz;
  sub_ns = (rem * UINT64_C(1000000000) + ((uint64_t)clk_hz / 2u)) /
           (uint64_t)clk_hz;
  return sec * UINT64_C(1000000000) + sub_ns;
}

static bool pwm_ticks_from_ns(uint32_t clk_hz, uint64_t ns, uint64_t *out_ticks)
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

static uint32_t pwm_ccr_from_duty_ppm(uint32_t arr, uint32_t duty_ppm)
{
  uint64_t steps;
  uint64_t ccr;

  if (duty_ppm == 0u)
    {
      return 0u;
    }

  if (duty_ppm >= OS_PWM_DUTY_PPM_MAX)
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

static uint32_t pwm_duty_ppm_from_ccr(uint32_t arr, uint32_t ccr)
{
  uint64_t steps = (uint64_t)arr + 1u;

  if (ccr >= steps)
    {
      return OS_PWM_DUTY_PPM_MAX;
    }

  return (uint32_t)(((uint64_t)ccr * UINT64_C(1000000) + (steps / 2u)) / steps);
}

static os_result stm32h7_pwm_open(os_pwm_backend *base)
{
  stm32h7_pwm_hw *hw;
  uint32_t clk_hz = 0u;
  uint32_t psc = 0u;
  uint32_t arr = 0u;
  bool active_low;
  bool idle_high;
  os_result res;

  if (base == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  if (hw->opened)
    {
      return OS_RESULT_OK;
    }

  res = stm32h7_tim_open_ref(hw->tim);
  if (res.code != OS_OK)
    {
      return res;
    }

  res = stm32h7_tim_get_timing(hw->tim, &clk_hz, &psc, &arr);
  if (res.code != OS_OK)
    {
      (void)stm32h7_tim_close_ref(hw->tim);
      return res;
    }

  hw->ccr = pwm_ccr_from_duty_ppm(arr, hw->cfg.initial_duty_ppm);
  hw->running = false;
  active_low = (hw->cfg.polarity == OS_PWM_POLARITY_ACTIVE_LOW);
  idle_high = (hw->cfg.idle_level == OS_PWM_IDLE_HIGH);

  /* Hold output deterministically at idle_level until os_pwm_start() */
  (void)stm32h7_tim_set_ccr(hw->tim, hw->channel, hw->ccr);
  res = stm32h7_tim_channel_clamp_idle(hw->tim, hw->channel,
                                       active_low, idle_high);
  if (res.code != OS_OK)
    {
      (void)stm32h7_tim_close_ref(hw->tim);
      return res;
    }

  hw->opened = true;
  return OS_RESULT_OK;
}

static os_result stm32h7_pwm_stop(os_pwm_backend *base)
{
  stm32h7_pwm_hw *hw;
  bool active_low;
  bool idle_high;

  if (base == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  active_low = (hw->cfg.polarity == OS_PWM_POLARITY_ACTIVE_LOW);
  idle_high = (hw->cfg.idle_level == OS_PWM_IDLE_HIGH);
  if (hw->running)
    {
      hw->running = false;
      return stm32h7_tim_channel_stop_pwm(hw->tim, hw->channel,
                                          active_low, idle_high);
    }

  return stm32h7_tim_channel_clamp_idle(hw->tim, hw->channel,
                                        active_low, idle_high);
}

static os_result stm32h7_pwm_close(os_pwm_backend *base)
{
  stm32h7_pwm_hw *hw;
  os_result stop_res = OS_RESULT_OK;
  os_result close_res = OS_RESULT_OK;

  if (base == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL)
    {
      return OS_RESULT_OK;
    }

  if (hw->running)
    {
      stop_res = stm32h7_pwm_stop(base);
    }

  if (hw->opened)
    {
      bool active_low = (hw->cfg.polarity == OS_PWM_POLARITY_ACTIVE_LOW);
      bool idle_high = (hw->cfg.idle_level == OS_PWM_IDLE_HIGH);

      (void)stm32h7_tim_channel_clamp_idle(hw->tim, hw->channel,
                                           active_low, idle_high);
      hw->opened = false;
      close_res = stm32h7_tim_close_ref(hw->tim);
    }

  return stop_res.code != OS_OK ? stop_res : close_res;
}

static os_result stm32h7_pwm_shutdown(os_pwm_backend *base)
{
  /* Session-level shutdown: stop & clamp output and release TIM refcount,
   * preserving probed slot state so subsequent os_pwm_open() succeeds.
   */
  return stm32h7_pwm_close(base);
}

static os_result stm32h7_pwm_start(os_pwm_backend *base)
{
  stm32h7_pwm_hw *hw;
  bool active_low;
  bool idle_high;
  os_result res;

  if (base == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL || !hw->opened)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  if (hw->running)
    {
      return OS_RESULT_OK;
    }

  active_low = (hw->cfg.polarity == OS_PWM_POLARITY_ACTIVE_LOW);
  idle_high = (hw->cfg.idle_level == OS_PWM_IDLE_HIGH);

  /* Single-lock atomic start: latches CCR via UG (when stopped) or direct
   * shadow load (when sibling active) BEFORE switching OCxM to PWM1.
   */
  res = stm32h7_tim_channel_start_pwm(hw->tim, hw->channel, hw->ccr,
                                      active_low, idle_high);
  if (res.code != OS_OK)
    {
      return res;
    }

  hw->running = true;
  return OS_RESULT_OK;
}

static os_result stm32h7_pwm_set_duty_ppm(os_pwm_backend *base,
                                          uint32_t duty_ppm)
{
  stm32h7_pwm_hw *hw;
  uint32_t clk_hz = 0u;
  uint32_t psc = 0u;
  uint32_t arr = 0u;
  uint32_t ccr;
  os_result res;

  if (base == NULL || duty_ppm > OS_PWM_DUTY_PPM_MAX)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL || !hw->opened)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  res = stm32h7_tim_get_timing(hw->tim, &clk_hz, &psc, &arr);
  if (res.code != OS_OK)
    {
      return res;
    }

  ccr = pwm_ccr_from_duty_ppm(arr, duty_ppm);
  res = stm32h7_tim_set_ccr(hw->tim, hw->channel, ccr);
  if (res.code == OS_OK)
    {
      hw->ccr = ccr;
    }

  return res;
}

static os_result stm32h7_pwm_set_pulse_ns(os_pwm_backend *base,
                                          uint64_t pulse_ns)
{
  stm32h7_pwm_hw *hw;
  uint32_t clk_hz = 0u;
  uint32_t psc = 0u;
  uint32_t arr = 0u;
  uint64_t steps;
  uint64_t period_ticks;
  uint64_t pulse_ticks = 0u;
  uint32_t ccr;
  os_result res;

  if (base == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL || !hw->opened)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  res = stm32h7_tim_get_timing(hw->tim, &clk_hz, &psc, &arr);
  if (res.code != OS_OK)
    {
      return res;
    }

  steps = (uint64_t)arr + 1u;
  period_ticks = (uint64_t)(psc + 1u) * steps;

  if (!pwm_ticks_from_ns(clk_hz, pulse_ns, &pulse_ticks))
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  if (pulse_ticks >= period_ticks)
    {
      ccr = arr + 1u;
    }
  else
    {
      uint64_t c = (pulse_ticks + ((uint64_t)(psc + 1u) / 2u)) /
                   (uint64_t)(psc + 1u);
      if (c > steps)
        {
          c = steps;
        }
      ccr = (uint32_t)c;
    }

  res = stm32h7_tim_set_ccr(hw->tim, hw->channel, ccr);
  if (res.code == OS_OK)
    {
      hw->ccr = ccr;
    }

  return res;
}

static os_result stm32h7_pwm_set_period_duty(os_pwm_backend *base,
                                             uint64_t period_ns,
                                             uint32_t duty_ppm)
{
  stm32h7_pwm_hw *hw;
  uint32_t new_ccr = 0u;
  os_result res;

  if (base == NULL || period_ns == 0u || duty_ppm > OS_PWM_DUTY_PPM_MAX)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL || !hw->opened)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  if (!hw->cfg.period_mutable || !stm32h7_tim_is_period_mutable(hw->tim))
    {
      return PWM_DRV_RES(OS_PERMISSION_DENIED);
    }

  res = stm32h7_tim_set_period_and_ccr(hw->tim, hw->channel, period_ns,
                                       duty_ppm, false, 0u, &new_ccr);
  if (res.code == OS_OK)
    {
      hw->ccr = new_ccr;
    }

  return res;
}

static os_result stm32h7_pwm_set_period_pulse(os_pwm_backend *base,
                                              uint64_t period_ns,
                                              uint64_t pulse_ns)
{
  stm32h7_pwm_hw *hw;
  uint32_t new_ccr = 0u;
  os_result res;

  if (base == NULL || period_ns == 0u || pulse_ns > period_ns)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL || !hw->opened)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  if (!hw->cfg.period_mutable || !stm32h7_tim_is_period_mutable(hw->tim))
    {
      return PWM_DRV_RES(OS_PERMISSION_DENIED);
    }

  res = stm32h7_tim_set_period_and_ccr(hw->tim, hw->channel, period_ns,
                                       0u, true, pulse_ns, &new_ccr);
  if (res.code == OS_OK)
    {
      hw->ccr = new_ccr;
    }

  return res;
}

static os_result stm32h7_pwm_get_info(os_pwm_backend *base, os_pwm_info *out)
{
  stm32h7_pwm_hw *hw;

  if (base == NULL || out == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  out->timer_clk_hz   = stm32h7_tim_get_clk_hz(hw->tim);
  out->polarity       = hw->cfg.polarity;
  out->idle_level     = hw->cfg.idle_level;
  out->period_mutable = hw->cfg.period_mutable;
  return OS_RESULT_OK;
}

static os_result stm32h7_pwm_get_state(os_pwm_backend *base, os_pwm_state *out)
{
  stm32h7_pwm_hw *hw;
  uint32_t clk_hz = 0u;
  uint32_t psc = 0u;
  uint32_t arr = 0u;
  uint64_t steps;
  uint64_t period_ticks;
  uint64_t eff_ccr;
  uint64_t pulse_ticks;
  os_result res;

  if (base == NULL || out == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  hw = OS_CONTAINER_OF(base, stm32h7_pwm_hw, base);
  if (!hw->in_use || hw->tim == NULL)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  res = stm32h7_tim_get_timing(hw->tim, &clk_hz, &psc, &arr);
  if (res.code != OS_OK)
    {
      return res;
    }

  steps = (uint64_t)arr + 1u;
  period_ticks = (uint64_t)(psc + 1u) * steps;
  eff_ccr = (uint64_t)hw->ccr > steps ? steps : (uint64_t)hw->ccr;
  pulse_ticks = (uint64_t)(psc + 1u) * eff_ccr;

  out->actual_period_ns = pwm_ns_from_ticks(clk_hz, period_ticks);
  out->actual_pulse_ns  = pwm_ns_from_ticks(clk_hz, pulse_ticks);
  out->actual_duty_ppm  = pwm_duty_ppm_from_ccr(arr, hw->ccr);
  out->resolution_steps = steps > UINT32_MAX ? UINT32_MAX : (uint32_t)steps;
  out->running          = hw->running;
  return OS_RESULT_OK;
}

static const os_pwm_backend_ops k_stm32h7_pwm_ops =
{
  .open             = stm32h7_pwm_open,
  .close            = stm32h7_pwm_close,
  .start            = stm32h7_pwm_start,
  .stop             = stm32h7_pwm_stop,
  .set_duty_ppm     = stm32h7_pwm_set_duty_ppm,
  .set_pulse_ns     = stm32h7_pwm_set_pulse_ns,
  .set_period_duty  = stm32h7_pwm_set_period_duty,
  .set_period_pulse = stm32h7_pwm_set_period_pulse,
  .get_info         = stm32h7_pwm_get_info,
  .get_state        = stm32h7_pwm_get_state,
  .shutdown         = stm32h7_pwm_shutdown
};

static os_result stm32h7_pwm_driver_probe(
    const os_device_desc *dev,
    const struct stm32h7_pwm_driver_config *cfg)
{
  stm32h7_tim_host *tim;
  const os_pwm_family_config_t *fcfg;
  stm32h7_pwm_hw *hw;
  os_pwm_dev *pwm_dev;
  uint32_t tim_num;
  uint32_t arr = 0u;

  if (dev == NULL || cfg == NULL || dev->parent == NULL ||
      dev->family_config == NULL)
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  if (dev->drv_priv == 0u)
    {
      return PWM_DRV_RES(OS_UNAVAILABLE);
    }

  tim = stm32h7_tim_find_by_device(dev->parent);
  if (tim == NULL)
    {
      return PWM_DRV_RES(OS_DEPENDENCY_FAILED);
    }

  if (stm32h7_tim_is_trgo_update(tim) ||
      cfg->channel < 1u || cfg->channel > stm32h7_tim_max_channels(tim))
    {
      return PWM_DRV_RES(OS_INVALID_ARGUMENT);
    }

  fcfg = (const os_pwm_family_config_t *)(uintptr_t)dev->family_config;
  if (fcfg->period_mutable && !stm32h7_tim_is_period_mutable(tim))
    {
      return PWM_DRV_RES(OS_CONFIG_CONFLICT);
    }

  tim_num = stm32h7_tim_get_instance_number(tim);
  (void)stm32h7_tim_get_timing(tim, NULL, NULL, &arr);

  /* Clamp the AF_PP pin immediately during probe so external power stages
   * never float between boot and the first os_pwm_open(). Per RM0468, gating
   * off the TIM APB clock via close_ref (without asserting APB*RSTR) freezes
   * TIM flip-flops and registers in place, so CCxE=1 + OCxM=FORCED_* (and
   * OSSI=1 + OISx on BDTR timers) continue actively driving idle_level.
   */
  {
    bool active_low = (fcfg->polarity == OS_PWM_POLARITY_ACTIVE_LOW);
    bool idle_high = (fcfg->idle_level == OS_PWM_IDLE_HIGH);
    os_result clamp_res = stm32h7_tim_open_ref(tim);

    if (clamp_res.code != OS_OK)
      {
        return clamp_res;
      }

    clamp_res = stm32h7_tim_channel_clamp_idle(tim, cfg->channel,
                                               active_low, idle_high);
    (void)stm32h7_tim_close_ref(tim);
    if (clamp_res.code != OS_OK)
      {
        return clamp_res;
      }
  }

  hw = (stm32h7_pwm_hw *)dev->drv_priv;
  hw->in_use              = true;
  hw->base.ops            = &k_stm32h7_pwm_ops;
  hw->tim                 = tim;
  hw->pwm_dev             = NULL;
  hw->cfg                 = *fcfg;
  hw->tim_instance_number = tim_num;
  hw->channel             = cfg->channel;
  hw->ccr                 = pwm_ccr_from_duty_ppm(arr, fcfg->initial_duty_ppm);
  hw->opened              = false;
  hw->running             = false;

  pwm_dev = os_pwm_backend_register(dev, &hw->base);
  if (pwm_dev == NULL)
    {
      hw->base.ops = NULL;
      hw->in_use = false;
      return PWM_DRV_RES(OS_IO_ERROR);
    }

  hw->pwm_dev = pwm_dev;
  return OS_RESULT_OK;
}

OS_DRIVER_WITH_PRIV(stm32h7_pwm_driver,
                    struct stm32h7_pwm_driver_config,
                    stm32h7_pwm_priv_storage,
                    stm32h7_pwm_driver_probe);
