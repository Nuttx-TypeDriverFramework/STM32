/* The selected part supplies initialization; these readers observe H7 clocks. */
#pragma once
#include <stdint.h>

uint32_t stm32h7_clock_initialize(void);
uint32_t stm32h7_clock_core_hz(void);
uint32_t stm32h7_clock_usart1_hz(void);
