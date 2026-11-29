#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_RCC_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_RCC_H

#include <arch/chip/stm32h7_variant.h>
#include <nuttx/typed/provider.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct stm32h7_rcc_config
{
  stm32h7_ll_bus_group bus_group;
  uint32_t ll_bus_periph;
  uint64_t hal_periph_clk;
};

OS_CLOCK_PROVIDER_DECLARE(stm32h7_rcc, struct stm32h7_rcc_config);

bool stm32h7_rcc_claim_early_clock(uint8_t bus_group,
                                   uint32_t ll_bus_periph);
void stm32h7_rcc_release_early_clock(uint8_t bus_group,
                                     uint32_t ll_bus_periph);

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_RCC_H */
