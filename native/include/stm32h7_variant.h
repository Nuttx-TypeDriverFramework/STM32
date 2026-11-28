#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_VARIANT_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_VARIANT_H

#include <nuttx/typed/platform.h>
#include <nuttx/typed/types.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef USE_HAL_DRIVER
#  ifdef UNUSED
#    undef UNUSED
#  endif
#  define UNUSED(x) ((void)(x))
#  ifdef FAR
#    define _STM32H7_SAVED_FAR
#    undef FAR
#  endif
#  include <stm32h7xx_hal.h>
#  include <stm32h7xx_ll_bus.h>
#  ifdef _STM32H7_SAVED_FAR
#    define FAR
#    undef _STM32H7_SAVED_FAR
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Canonical bus master IDs & cache geometry across STM32H7 (RM0468 Table 6) */

#define STM32H7_CPU_MASTER_ID         1u
#define STM32H7_DMA1_MASTER_ID        2u
#define STM32H7_DMA2_MASTER_ID        3u
#define STM32H7_BDMA_MASTER_ID        4u
#define STM32H7_MDMA_MASTER_ID        5u
#define STM32H7_SDMMC1_IDMA_MASTER_ID 6u
#define STM32H7_SDMMC2_IDMA_MASTER_ID 7u
#define STM32H7_ETH_DMA_MASTER_ID     8u
#define STM32H7_DCACHE_LINE_BYTES     32u

/* Stage-0 early clock blob magic ("CKH7") */
#define STM32H7_EARLY_CLOCK_MAGIC     UINT32_C(0x37484B43)

typedef enum stm32h7_ll_bus_group
{
  STM32H7_LL_BUS_AHB1_GRP1 = 1u,
  STM32H7_LL_BUS_AHB2_GRP1 = 2u,
  STM32H7_LL_BUS_AHB3_GRP1 = 3u,
  STM32H7_LL_BUS_AHB4_GRP1 = 4u,
  STM32H7_LL_BUS_APB1_GRP1 = 5u,
  STM32H7_LL_BUS_APB1_GRP2 = 6u,
  STM32H7_LL_BUS_APB2_GRP1 = 7u,
  STM32H7_LL_BUS_APB3_GRP1 = 8u,
  STM32H7_LL_BUS_APB4_GRP1 = 9u
} stm32h7_ll_bus_group;

typedef struct stm32h7_clock_plan_t
{
  uint32_t hse_hz;
  uint32_t cpu_hz;
  uint32_t hclk_hz;
  uint32_t apb1_divider;
  uint32_t apb2_divider;
  uint32_t apb3_divider;
  uint32_t apb4_divider;
  uint32_t pll1_m;
  uint32_t pll1_n;
  uint32_t pll1_p;
  uint32_t pll_source;
  uint32_t sysclk_source;
  uint32_t vos_scale;
} stm32h7_clock_plan_t;

bool stm32h7_ll_bus_clock_control(uint8_t bus_group,
                                  uint32_t periph_mask,
                                  bool enable,
                                  bool pulse_reset);

uint32_t stm32h7_periph_clock_hz(uint64_t hal_periph_clk);

/* Sub-series silicon hooks (chip/stm32h7<line>/) */

void stm32h7_variant_supply_init(void);
uint32_t stm32h7_variant_clock_init(const os_dtb_early_header *hdr);
uint32_t stm32h7_variant_core_clock_hz(void);
os_result stm32h7_variant_silicon_identify(uint32_t *out_dev_id,
                                           uint16_t *out_rev_id);

const uint8_t *stm32h7_stage0_dtb_blob(uint32_t *out_max_bytes,
                                       uint32_t *out_boot_flags);

os_result stm32h7_memory_initialize(const os_platform_boot_desc *boot_desc);
os_result stm32h7_memory_refresh_live_policy(void);

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_VARIANT_H */
