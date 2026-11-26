#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_VARIANT_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_VARIANT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/types.h>

#ifdef USE_HAL_DRIVER
#  ifdef UNUSED
#    undef UNUSED
#  endif
#  define UNUSED(x) ((void)(x))
#  ifdef FAR
#    undef FAR
#    include "stm32h7xx_hal.h"
#    include "stm32h7xx_ll_bus.h"
#    define FAR
#  else
#    include "stm32h7xx_hal.h"
#    include "stm32h7xx_ll_bus.h"
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Canonical bus master IDs & cache geometry shared across the STM32H7 family */

#define STM32H7_CPU_MASTER_ID      1u
#define STM32H7_DMA1_MASTER_ID     2u
#define STM32H7_DMA2_MASTER_ID     3u
#define STM32H7_DCACHE_LINE_BYTES  32u

/* Canonical chip-wide shared provider device IDs */

#define STM32H7_PROVIDER_DEV_RCC   100u
#define STM32H7_PROVIDER_DEV_GPIO  101u
#define STM32H7_PROVIDER_DEV_IRQ   102u
#define STM32H7_PROVIDER_DEV_DMA   103u

typedef struct stm32h7_memory_region
{
  uintptr_t base;
  size_t    bytes;
  uint8_t   access;
  uint8_t   dma12_reachable;
  uint8_t   cacheable_sram;
} stm32h7_memory_region;

/* Parameterized ST LL bus clock group IDs (HAL only offers per-instance token-pasted macros) */

typedef enum stm32h7_ll_bus_group
{
  STM32H7_LL_BUS_AHB1_GRP1 = 1,
  STM32H7_LL_BUS_AHB2_GRP1 = 2,
  STM32H7_LL_BUS_AHB3_GRP1 = 3,
  STM32H7_LL_BUS_AHB4_GRP1 = 4,
  STM32H7_LL_BUS_APB1_GRP1 = 5,
  STM32H7_LL_BUS_APB1_GRP2 = 6,
  STM32H7_LL_BUS_APB2_GRP1 = 7,
  STM32H7_LL_BUS_APB3_GRP1 = 8,
  STM32H7_LL_BUS_APB4_GRP1 = 9
} stm32h7_ll_bus_group;

bool stm32h7_ll_bus_clock_control(uint8_t bus_group, uint32_t periph_mask,
                                  bool enable, bool pulse_reset);

#ifdef USE_HAL_DRIVER

/* Official ST HAL / LL descriptors emitted directly in platform_description.c */

typedef struct stm32h7_clock_hw_config
{
  uint8_t  bus_group;
  uint32_t ll_bus_periph;
  uint64_t hal_periph_clk;
} stm32h7_clock_hw_config;

typedef struct stm32h7_pin_hw_entry
{
  GPIO_TypeDef    *port;
  uint32_t         ahb4_periph;
  uint8_t          port_index;
  uint8_t          has_sleep;
  uint8_t          initial_set;
  GPIO_InitTypeDef active;
  GPIO_InitTypeDef sleep;
} stm32h7_pin_hw_entry;

typedef struct stm32h7_pin_state_hw_config
{
  const stm32h7_pin_hw_entry *entries;
  uint32_t                    entry_count;
} stm32h7_pin_state_hw_config;

typedef struct stm32h7_irq_hw_config
{
  IRQn_Type irqn;
  uint8_t   priority;
} stm32h7_irq_hw_config;

typedef struct stm32h7_dma_route_hw_config
{
  DMA_TypeDef        *controller;
  DMA_Stream_TypeDef *stream;
  uint32_t            ll_stream;
  uint32_t            ahb1_periph;
  IRQn_Type           irqn;
  uint8_t             irq_priority;
  DMA_InitTypeDef     init;
} stm32h7_dma_route_hw_config;

typedef struct stm32h7_uart_hw_config
{
  USART_TypeDef             *instance;
  uint8_t                    enable_fifo;
  uint32_t                   tx_fifo_thresh;
  uint32_t                   rx_fifo_thresh;
  uint64_t                   hal_periph_clk;
  UART_InitTypeDef           init_defaults;
  UART_AdvFeatureInitTypeDef adv_defaults;
} stm32h7_uart_hw_config;

uint32_t stm32h7_periph_clock_hz(uint64_t hal_periph_clk);

#endif /* USE_HAL_DRIVER */

/* Sub-series silicon contract implemented per silicon line (chip/stm32h7<line>/) */

void stm32h7_variant_supply_init(void);
uint32_t stm32h7_variant_clock_init(void);
uint32_t stm32h7_variant_core_clock_hz(void);

os_result stm32h7_variant_silicon_identify(uint32_t *out_dev_id,
                                           uint16_t *out_rev_id);
const stm32h7_memory_region *stm32h7_variant_memory_map(size_t *out_count);

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_VARIANT_H */
