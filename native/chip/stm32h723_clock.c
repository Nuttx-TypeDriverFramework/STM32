/* Clock switching runs before SysTick can serve HAL timeout loops. */
#include <arch/chip/stm32h723_clock.h>
#include <arch/chip/stm32h7_clock.h>
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_pwr.h"
#include "stm32h7xx_ll_rcc.h"

#ifndef STM32H723xx
#  error "This VOS0 clock sequence requires STM32H723"
#endif

bool stm32h723_clock_matches_plan(void)
{
  const struct stm32h723_clock_plan *plan = &g_stm32h723_clock_plan;
  return LL_RCC_HSI_IsReady() && LL_RCC_HSI_GetDivider() == LL_RCC_HSI_DIV1 &&
         LL_RCC_GetSysClkSource() == plan->sysclk_status &&
         LL_RCC_PLL1_IsReady() && LL_RCC_PLL1P_IsEnabled() &&
         !LL_RCC_PLL1FRACN_IsEnabled() &&
         LL_RCC_PLL_GetSource() == plan->pll1_source &&
         LL_RCC_PLL1_GetM() == plan->pll1_m &&
         LL_RCC_PLL1_GetN() == plan->pll1_n &&
         LL_RCC_PLL1_GetP() == plan->pll1_p &&
         (READ_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLL1RGE) >>
          RCC_PLLCFGR_PLL1RGE_Pos) == plan->pll1_input_range &&
         LL_RCC_GetSysPrescaler() == plan->cpu_prescaler &&
         LL_RCC_GetAHBPrescaler() == plan->ahb_prescaler &&
         LL_RCC_GetAPB1Prescaler() == plan->apb1_prescaler &&
         LL_RCC_GetAPB2Prescaler() == plan->apb2_prescaler &&
         LL_RCC_GetAPB3Prescaler() == plan->apb3_prescaler &&
         LL_RCC_GetAPB4Prescaler() == plan->apb4_prescaler;
}

uint32_t stm32h723_clock_usart1_hz(void)
{
  if (!stm32h723_clock_matches_plan() ||
      LL_RCC_GetUSARTClockSource(LL_RCC_USART16_CLKSOURCE) !=
        g_stm32h723_clock_plan.usart1_source)
    {
      return 0;
    }
  return stm32h7_clock_usart1_hz();
}

uint32_t stm32h7_clock_initialize(void)
{
  const struct stm32h723_clock_plan *plan = &g_stm32h723_clock_plan;
  if (plan->axi_sram_workaround)
    {
      GPV->AXI_TARG7_FN_MOD = 1u;
      __DSB();
    }

  /* A bootloader can hand over a running PLL. Move the CPU to HSI first. */
  LL_RCC_HSI_Enable();
  while (!LL_RCC_HSI_IsReady())
    {
    }
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
  while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
    {
    }
  LL_RCC_PLL1_Disable();
  LL_RCC_PLL2_Disable();
  LL_RCC_PLL3_Disable();
  while (LL_RCC_PLL1_IsReady() || LL_RCC_PLL2_IsReady() || LL_RCC_PLL3_IsReady())
    {
    }

  if (LL_RCC_HSI_GetDivider() != LL_RCC_HSI_DIV1)
    {
      LL_RCC_HSI_SetDivider(LL_RCC_HSI_DIV1);
      while (!LL_RCC_HSI_IsDividerReady())
        {
        }
    }
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  LL_PWR_ConfigSupply(LL_PWR_LDO_SUPPLY);
  while (!LL_PWR_IsActiveFlag_ACTVOS())
    {
    }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE0);
  while (!LL_PWR_IsActiveFlag_VOS())
    {
    }

  LL_RCC_HSE_Disable();
  while (LL_RCC_HSE_IsReady())
    {
    }
  if (plan->pll1_source == LL_RCC_PLLSOURCE_HSE)
    {
      LL_RCC_HSE_DisableBypass();
      LL_RCC_HSE_Enable();
      while (!LL_RCC_HSE_IsReady())
        {
        }
    }
  LL_RCC_PLL_SetSource(plan->pll1_source);
  LL_RCC_PLL1_SetM(plan->pll1_m);
  LL_RCC_PLL1_SetN(plan->pll1_n);
  LL_RCC_PLL1_SetP(plan->pll1_p);
  LL_RCC_PLL1FRACN_Disable();
  LL_RCC_PLL1_SetVCOInputRange(plan->pll1_input_range);
  LL_RCC_PLL1_SetVCOOutputRange(LL_RCC_PLLVCORANGE_WIDE);
  LL_RCC_PLL1P_Enable();
  LL_RCC_PLL1_Enable();
  while (!LL_RCC_PLL1_IsReady())
    {
    }

  MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY | FLASH_ACR_WRHIGHFREQ,
             FLASH_ACR_LATENCY_3WS | FLASH_ACR_WRHIGHFREQ_1);
  while (READ_BIT(FLASH->ACR, FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_3WS)
    {
    }
  LL_RCC_SetSysPrescaler(plan->cpu_prescaler);
  LL_RCC_SetAHBPrescaler(plan->ahb_prescaler);
  LL_RCC_SetAPB1Prescaler(plan->apb1_prescaler);
  LL_RCC_SetAPB2Prescaler(plan->apb2_prescaler);
  LL_RCC_SetAPB3Prescaler(plan->apb3_prescaler);
  LL_RCC_SetAPB4Prescaler(plan->apb4_prescaler);
  LL_RCC_SetSysClkSource(plan->sysclk_source);
  while (LL_RCC_GetSysClkSource() != plan->sysclk_status)
    {
    }

  LL_RCC_SetUSARTClockSource(plan->usart1_source);
  __HAL_RCC_D2SRAM1_CLK_ENABLE();
  __HAL_RCC_D2SRAM2_CLK_ENABLE();
  LL_AHB4_GRP1_EnableClock(plan->uart_gpio_clock);
  __HAL_RCC_USART1_CLK_ENABLE();
  return stm32h7_clock_core_hz();
}
