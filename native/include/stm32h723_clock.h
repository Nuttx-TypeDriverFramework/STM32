/* Selected H723 RCC settings, using the encodings of the ST LL API. */
#pragma once
#include <stdint.h>
#include <stdbool.h>

struct stm32h723_clock_plan
{
  uint32_t sysclk_source;
  uint32_t sysclk_status;
  uint32_t pll1_source;
  uint32_t pll1_input_range;
  uint32_t cpu_prescaler;
  uint32_t ahb_prescaler;
  uint32_t apb1_prescaler;
  uint32_t apb2_prescaler;
  uint32_t apb3_prescaler;
  uint32_t apb4_prescaler;
  uint32_t usart1_source;
  bool axi_sram_workaround;
  uint32_t hse_hz;
  uint32_t pll1_m;
  uint32_t pll1_n;
  uint32_t pll1_p;
  uint32_t uart_gpio_clock;
};

extern const struct stm32h723_clock_plan g_stm32h723_clock_plan;
bool stm32h723_clock_matches_plan(void);
uint32_t stm32h723_clock_usart1_hz(void);
