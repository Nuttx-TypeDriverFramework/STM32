/* STM32H723 HAL-First Power Supply, VOS0..3, PLL1, Flash & Clock Tree */
#include <arch/chip/stm32h7_variant.h>
#include <generated/typed/stm32h7_config.h>

#include <stdbool.h>
#include <stdint.h>
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_pwr.h"

#ifndef STM32H723xx
#  error "stm32h723_clock.c requires STM32H723xx"
#endif

enum h723_clock_stage
{
  CLOCK_STAGE_SAFE_HSI = 1,
  CLOCK_STAGE_PLL_STOP,
  CLOCK_STAGE_VOS,
  CLOCK_STAGE_OSC_PLL,
  CLOCK_STAGE_BUS_FLASH,
  CLOCK_STAGE_PERIPH_MUX,
  CLOCK_STAGE_VERIFY
};

static volatile enum h723_clock_stage g_clock_failure;

static __attribute__((noreturn)) void clock_failed(enum h723_clock_stage stage)
{
  g_clock_failure = stage;
  for (;;)
    {
      __NOP();
    }
}

/* LL used before .bss/.data init because Run* mode forbids SRAM stack writes */
__attribute__((optimize("O2"), no_instrument_function))
void stm32h7_variant_supply_init(void)
{
  uint32_t timeout = 0x100000u;

  if (__HAL_PWR_GET_FLAG(PWR_FLAG_SCUEN) != 0u)
    {
      LL_PWR_ConfigSupply(DT_STM32H7_LL_PWR_SUPPLY);
    }
  else if (LL_PWR_GetSupply() != DT_STM32H7_LL_PWR_SUPPLY)
    {
      for (;;)
        {
          __NOP();
        }
    }

  while (LL_PWR_IsActiveFlag_ACTVOS() == 0u)
    {
      if (--timeout == 0u)
        {
          for (;;)
            {
              __NOP();
            }
        }
    }
}

uint32_t stm32h7_variant_core_clock_hz(void)
{
  (void)HAL_RCC_GetHCLKFreq();
  return SystemCoreClock;
}

uint32_t stm32h7_variant_clock_init(void)
{
  RCC_OscInitTypeDef osc_init = DT_STM32H7_RCC_OSC_INIT;
  RCC_ClkInitTypeDef clk_init = DT_STM32H7_RCC_CLK_INIT;
  RCC_PeriphCLKInitTypeDef periph_init = DT_STM32H7_RCC_PERIPH_CLK_INIT;
  uint32_t timeout;
  uint32_t hz;

  /* Park SYSCLK on HSI before reconfiguring inherited PLLs */
  if (__HAL_RCC_GET_SYSCLK_SOURCE() != RCC_SYSCLKSOURCE_STATUS_HSI)
    {
      RCC_OscInitTypeDef hsi_osc = { 0 };
      RCC_ClkInitTypeDef hsi_clk = { 0 };
      hsi_osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
      hsi_osc.HSIState = RCC_HSI_DIV1;
      hsi_osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
      hsi_osc.PLL.PLLState = RCC_PLL_NONE;
      if (HAL_RCC_OscConfig(&hsi_osc) != HAL_OK)
        {
          clock_failed(CLOCK_STAGE_SAFE_HSI);
        }

      hsi_clk.ClockType = RCC_CLOCKTYPE_SYSCLK;
      hsi_clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
      if (HAL_RCC_ClockConfig(&hsi_clk, FLASH_LATENCY_DEFAULT) != HAL_OK)
        {
          clock_failed(CLOCK_STAGE_SAFE_HSI);
        }
    }

  __HAL_RCC_PLL_DISABLE();
  __HAL_RCC_PLL2_DISABLE();
  __HAL_RCC_PLL3_DISABLE();
  timeout = 1000000u;
  while (__HAL_RCC_GET_FLAG(RCC_FLAG_PLLRDY) ||
         __HAL_RCC_GET_FLAG(RCC_FLAG_PLL2RDY) ||
         __HAL_RCC_GET_FLAG(RCC_FLAG_PLL3RDY))
    {
      if (--timeout == 0u)
        {
          clock_failed(CLOCK_STAGE_PLL_STOP);
        }
    }

  __HAL_RCC_SYSCFG_CLK_ENABLE();
  if (HAL_PWREx_ControlVoltageScaling(DT_STM32H7_VOS_SCALE) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_VOS);
    }

  if (HAL_RCC_OscConfig(&osc_init) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_OSC_PLL);
    }

  if (HAL_RCC_ClockConfig(&clk_init, DT_STM32H7_FLASH_LATENCY) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_BUS_FLASH);
    }

  __HAL_FLASH_SET_PROGRAM_DELAY(DT_STM32H7_FLASH_DELAY);

  if (HAL_RCCEx_PeriphCLKConfig(&periph_init) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_PERIPH_MUX);
    }

  __HAL_RCC_D2SRAM1_CLK_ENABLE();
  __HAL_RCC_D2SRAM2_CLK_ENABLE();

  hz = stm32h7_variant_core_clock_hz();
  if (hz != DT_STM32H7_CPU_HZ)
    {
      clock_failed(CLOCK_STAGE_VERIFY);
    }

  return hz;
}
