#include <arch/chip/stm32h7_clock.h>
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_rcc.h"

uint32_t stm32h7_clock_core_hz(void)
{
  /* HAL decodes the live source, PLL and CPU prescaler into SystemCoreClock. */
  (void)HAL_RCC_GetHCLKFreq();
  return SystemCoreClock;
}

uint32_t stm32h7_clock_usart1_hz(void)
{
  if (!__HAL_RCC_USART1_IS_CLK_ENABLED())
    {
      return 0;
    }
  switch (LL_RCC_GetUSARTClockSource(LL_RCC_USART16_CLKSOURCE))
    {
      case LL_RCC_USART16_CLKSOURCE_PCLK2:
        return HAL_RCC_GetPCLK2Freq();
      case LL_RCC_USART16_CLKSOURCE_HSI:
        return LL_RCC_HSI_IsReady() ?
          HSI_VALUE >> (LL_RCC_HSI_GetDivider() >> RCC_CR_HSIDIV_Pos) : 0;
      default:
        return 0;
    }
}
