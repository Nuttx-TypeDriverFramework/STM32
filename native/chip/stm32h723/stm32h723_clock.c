/* STM32H723 HAL-First Power Supply, VOS0..3, PLL1, Flash & Clock Tree */
#include <arch/chip/stm32h7_variant.h>
#include <nuttx/typed/platform.h>

#include <stdbool.h>
#include <stdint.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_pwr.h>

#ifndef STM32H723xx
#  error "stm32h723_clock.c requires STM32H723xx"
#endif

uint32_t g_stm32h7_hse_hz = 8000000u;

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
      LL_PWR_ConfigSupply(LL_PWR_LDO_SUPPLY);
    }
  else if (LL_PWR_GetSupply() != LL_PWR_LDO_SUPPLY)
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

static uint32_t map_sysclk_div(uint32_t div)
{
  switch (div)
    {
      case 1u:   return RCC_SYSCLK_DIV1;
      case 2u:   return RCC_SYSCLK_DIV2;
      case 4u:   return RCC_SYSCLK_DIV4;
      case 8u:   return RCC_SYSCLK_DIV8;
      case 16u:  return RCC_SYSCLK_DIV16;
      case 64u:  return RCC_SYSCLK_DIV64;
      case 128u: return RCC_SYSCLK_DIV128;
      case 256u: return RCC_SYSCLK_DIV256;
      case 512u: return RCC_SYSCLK_DIV512;
      default:   return RCC_SYSCLK_DIV1;
    }
}

static uint32_t map_ahb_div(uint32_t div)
{
  switch (div)
    {
      case 1u:   return RCC_HCLK_DIV1;
      case 2u:   return RCC_HCLK_DIV2;
      case 4u:   return RCC_HCLK_DIV4;
      case 8u:   return RCC_HCLK_DIV8;
      case 16u:  return RCC_HCLK_DIV16;
      case 64u:  return RCC_HCLK_DIV64;
      case 128u: return RCC_HCLK_DIV128;
      case 256u: return RCC_HCLK_DIV256;
      case 512u: return RCC_HCLK_DIV512;
      default:   return RCC_HCLK_DIV2;
    }
}

static uint32_t map_apb1_div(uint32_t div)
{
  switch (div)
    {
      case 1u:  return RCC_APB1_DIV1;
      case 2u:  return RCC_APB1_DIV2;
      case 4u:  return RCC_APB1_DIV4;
      case 8u:  return RCC_APB1_DIV8;
      case 16u: return RCC_APB1_DIV16;
      default:  return RCC_APB1_DIV2;
    }
}

static uint32_t map_apb2_div(uint32_t div)
{
  switch (div)
    {
      case 1u:  return RCC_APB2_DIV1;
      case 2u:  return RCC_APB2_DIV2;
      case 4u:  return RCC_APB2_DIV4;
      case 8u:  return RCC_APB2_DIV8;
      case 16u: return RCC_APB2_DIV16;
      default:  return RCC_APB2_DIV2;
    }
}

static uint32_t map_apb3_div(uint32_t div)
{
  switch (div)
    {
      case 1u:  return RCC_APB3_DIV1;
      case 2u:  return RCC_APB3_DIV2;
      case 4u:  return RCC_APB3_DIV4;
      case 8u:  return RCC_APB3_DIV8;
      case 16u: return RCC_APB3_DIV16;
      default:  return RCC_APB3_DIV2;
    }
}

static uint32_t map_apb4_div(uint32_t div)
{
  switch (div)
    {
      case 1u:  return RCC_APB4_DIV1;
      case 2u:  return RCC_APB4_DIV2;
      case 4u:  return RCC_APB4_DIV4;
      case 8u:  return RCC_APB4_DIV8;
      case 16u: return RCC_APB4_DIV16;
      default:  return RCC_APB4_DIV2;
    }
}

static void compute_flash_timing(uint32_t vos_scale,
                                 uint32_t hclk_hz,
                                 uint32_t *out_latency,
                                 uint32_t *out_delay)
{
  uint32_t step_hz;
  uint32_t ws;

  if (vos_scale == PWR_REGULATOR_VOLTAGE_SCALE0 ||
      vos_scale == PWR_REGULATOR_VOLTAGE_SCALE1)
    {
      step_hz = 70000000u;
    }
  else if (vos_scale == PWR_REGULATOR_VOLTAGE_SCALE2)
    {
      step_hz = 55000000u;
    }
  else
    {
      step_hz = 45000000u;
    }

  ws = hclk_hz > 0u ? ((hclk_hz - 1u) / step_hz) : 0u;
  switch (ws)
    {
      case 0u: *out_latency = FLASH_LATENCY_0; break;
      case 1u: *out_latency = FLASH_LATENCY_1; break;
      case 2u: *out_latency = FLASH_LATENCY_2; break;
      case 3u: *out_latency = FLASH_LATENCY_3; break;
      default: *out_latency = FLASH_LATENCY_4; break;
    }

  if (hclk_hz <= 70000000u)
    {
      *out_delay = FLASH_PROGRAMMING_DELAY_0;
    }
  else if (hclk_hz <= 185000000u)
    {
      *out_delay = FLASH_PROGRAMMING_DELAY_1;
    }
  else if (hclk_hz <= 225000000u)
    {
      *out_delay = FLASH_PROGRAMMING_DELAY_2;
    }
  else
    {
      *out_delay = FLASH_PROGRAMMING_DELAY_3;
    }
}

uint32_t stm32h7_variant_clock_init(const os_dtb_early_header *hdr)
{
  RCC_OscInitTypeDef osc_init = { 0 };
  RCC_ClkInitTypeDef clk_init = { 0 };
  RCC_PeriphCLKInitTypeDef periph_init = { 0 };
  uint32_t timeout;
  uint32_t hse_hz;
  uint32_t pll_src;
  uint32_t pll_m;
  uint32_t pll_n;
  uint32_t pll_p;
  uint32_t sys_src;
  uint32_t cpu_div;
  uint32_t ahb_div;
  uint32_t apb_packed;
  uint32_t vos_scale;
  uint32_t expected_cpu_hz;
  uint32_t expected_hclk_hz;
  uint32_t mux_flags;
  uint32_t flash_latency = FLASH_LATENCY_DEFAULT;
  uint32_t flash_delay = FLASH_PROGRAMMING_DELAY_2;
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

  if (hdr == NULL ||
      (hdr->flags & OS_DTB_FLAG_EARLY_CLOCK) == 0u ||
      hdr->clock_words[0] != STM32H7_EARLY_CLOCK_MAGIC ||
      hdr->clock_words[1] != 1u)
    {
      __HAL_RCC_D2SRAM1_CLK_ENABLE();
      __HAL_RCC_D2SRAM2_CLK_ENABLE();
      return stm32h7_variant_core_clock_hz();
    }

  hse_hz           = hdr->clock_words[2];
  pll_src          = hdr->clock_words[3];
  pll_m            = hdr->clock_words[4];
  pll_n            = hdr->clock_words[5];
  pll_p            = hdr->clock_words[6];
  sys_src          = hdr->clock_words[7];
  cpu_div          = hdr->clock_words[8];
  ahb_div          = hdr->clock_words[9];
  apb_packed       = hdr->clock_words[10];
  vos_scale        = hdr->clock_words[11];
  expected_cpu_hz  = hdr->clock_words[12];
  expected_hclk_hz = hdr->clock_words[13];
  mux_flags        = hdr->clock_words[14];

  if (hse_hz != 0u)
    {
      g_stm32h7_hse_hz = hse_hz;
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
  if (HAL_PWREx_ControlVoltageScaling(vos_scale) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_VOS);
    }

  osc_init.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  osc_init.HSIState = RCC_HSI_DIV1;
  osc_init.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  if (sys_src == RCC_SYSCLKSOURCE_PLLCLK && pll_src == RCC_PLLSOURCE_HSE)
    {
      osc_init.OscillatorType |= RCC_OSCILLATORTYPE_HSE;
      osc_init.HSEState = RCC_HSE_ON;
    }

  if (sys_src == RCC_SYSCLKSOURCE_PLLCLK)
    {
      uint32_t pll_in_hz =
          (pll_src == RCC_PLLSOURCE_HSE ? g_stm32h7_hse_hz : 64000000u) /
          (pll_m > 0u ? pll_m : 1u);
      uint64_t vco_hz = (uint64_t)pll_in_hz * (uint64_t)pll_n;
      uint32_t pll_q = (uint32_t)((vco_hz + 199999999ULL) / 200000000ULL);

      if (pll_q < 4u)
        {
          pll_q = 4u;
        }
      if (pll_q > 128u)
        {
          pll_q = 128u;
        }

      osc_init.PLL.PLLState = RCC_PLL_ON;
      osc_init.PLL.PLLSource = pll_src;
      osc_init.PLL.PLLM = pll_m;
      osc_init.PLL.PLLN = pll_n;
      osc_init.PLL.PLLP = pll_p;
      osc_init.PLL.PLLQ = pll_q;
      osc_init.PLL.PLLR = 2u;
      osc_init.PLL.PLLRGE = pll_in_hz >= 8000000u ? RCC_PLL1VCIRANGE_3 :
                            pll_in_hz >= 4000000u ? RCC_PLL1VCIRANGE_2 :
                            pll_in_hz >= 2000000u ? RCC_PLL1VCIRANGE_1 :
                                                    RCC_PLL1VCIRANGE_0;
      osc_init.PLL.PLLVCOSEL =
          (pll_in_hz <= 2000000u && vco_hz <= 420000000ULL) ?
              RCC_PLL1VCOMEDIUM : RCC_PLL1VCOWIDE;
      osc_init.PLL.PLLFRACN = 0u;
    }
  else
    {
      osc_init.PLL.PLLState = RCC_PLL_NONE;
    }

  if (HAL_RCC_OscConfig(&osc_init) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_OSC_PLL);
    }

  compute_flash_timing(vos_scale, expected_hclk_hz, &flash_latency, &flash_delay);

  clk_init.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 |
                       RCC_CLOCKTYPE_D3PCLK1 | RCC_CLOCKTYPE_D1PCLK1;
  clk_init.SYSCLKSource   = sys_src;
  clk_init.SYSCLKDivider  = map_sysclk_div(cpu_div);
  clk_init.AHBCLKDivider  = map_ahb_div(ahb_div);
  clk_init.APB1CLKDivider = map_apb1_div(apb_packed & 0xFFu);
  clk_init.APB2CLKDivider = map_apb2_div((apb_packed >> 8) & 0xFFu);
  clk_init.APB3CLKDivider = map_apb3_div((apb_packed >> 16) & 0xFFu);
  clk_init.APB4CLKDivider = map_apb4_div((apb_packed >> 24) & 0xFFu);

  if (HAL_RCC_ClockConfig(&clk_init, flash_latency) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_BUS_FLASH);
    }

  __HAL_FLASH_SET_PROGRAM_DELAY(flash_delay);

  periph_init.PeriphClockSelection = RCC_PERIPHCLK_USART16 |
                                     RCC_PERIPHCLK_USART234578 |
                                     RCC_PERIPHCLK_LPUART1 |
                                     RCC_PERIPHCLK_SPI123 |
                                     RCC_PERIPHCLK_SPI45 |
                                     RCC_PERIPHCLK_SPI6;
  periph_init.Usart16ClockSelection =
      (mux_flags & 1u) != 0u ? RCC_USART16910CLKSOURCE_HSI :
                               RCC_USART16910CLKSOURCE_D2PCLK2;
  periph_init.Usart234578ClockSelection =
      (mux_flags & 2u) != 0u ? RCC_USART234578CLKSOURCE_HSI :
                               RCC_USART234578CLKSOURCE_D2PCLK1;
  periph_init.Lpuart1ClockSelection =
      (mux_flags & 4u) != 0u ? RCC_LPUART1CLKSOURCE_HSI :
                               RCC_LPUART1CLKSOURCE_D3PCLK1;

  /* DS13313: SPI4/5 & SPI6 kernel clocks must not exceed 125 MHz at VOS0 */
  periph_init.Spi45ClockSelection =
      HAL_RCC_GetPCLK2Freq() <= 125000000u ? RCC_SPI45CLKSOURCE_D2PCLK2 :
                                             RCC_SPI45CLKSOURCE_HSI;
  periph_init.Spi6ClockSelection =
      HAL_RCCEx_GetD3PCLK1Freq() <= 125000000u ? RCC_SPI6CLKSOURCE_D3PCLK1 :
                                                 RCC_SPI6CLKSOURCE_HSI;

  if (sys_src == RCC_SYSCLKSOURCE_PLLCLK)
    {
      periph_init.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL;
    }
  else
    {
      periph_init.PeriphClockSelection |= RCC_PERIPHCLK_CKPER;
      periph_init.CkperClockSelection = RCC_CLKPSOURCE_HSI;
      periph_init.Spi123ClockSelection = RCC_SPI123CLKSOURCE_CLKP;
    }

  if (HAL_RCCEx_PeriphCLKConfig(&periph_init) != HAL_OK)
    {
      clock_failed(CLOCK_STAGE_PERIPH_MUX);
    }

  __HAL_RCC_D2SRAM1_CLK_ENABLE();
  __HAL_RCC_D2SRAM2_CLK_ENABLE();

  hz = stm32h7_variant_core_clock_hz();
  if (expected_cpu_hz != 0u && hz != expected_cpu_hz)
    {
      clock_failed(CLOCK_STAGE_VERIFY);
    }

  return hz;
}
