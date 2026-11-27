/* STM32H7 multi-master DMA & live MPU/SCB cache-policy topology registration */
#include <nuttx/config.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/platform.h>
#include <arch/chip/stm32h7_cache.h>
#include <arch/chip/stm32h7_variant.h>

#include <stddef.h>
#include <stdint.h>

#define STM32H7_MAX_WINDOWS 16u
#define MEM_RES(c)          ((os_result){ (c), OS_DOMAIN_MEMORY, 0u, 0u })

#define STM32H7_D2_MASTERS_MASK \
  ((UINT64_C(1) << STM32H7_DMA1_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_DMA2_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_MDMA_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_SDMMC2_IDMA_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_ETH_DMA_MASTER_ID))

#define STM32H7_D3_MASTERS_MASK \
  ((UINT64_C(1) << STM32H7_BDMA_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_MDMA_MASTER_ID))

_Alignas(STM32H7_DCACHE_LINE_BYTES)
static uint8_t g_stm32h7_d2_bounce[4096u]
    __attribute__((section(".bss.dma_nc_d2_bounce")));

_Alignas(STM32H7_DCACHE_LINE_BYTES)
static uint8_t g_stm32h7_d3_bounce[512u]
    __attribute__((section(".bss.dma_nc_d3_bounce")));

static os_memory_window g_stm32h7_windows[STM32H7_MAX_WINDOWS];
static os_dma_bounce_pool g_stm32h7_bounce_pools[2];
static os_memory_topology g_stm32h7_topology;

os_result stm32h7_memory_initialize(const os_platform_boot_desc *boot_desc)
{
  uint32_t i;

  if (boot_desc == NULL ||
      boot_desc->memory_windows == NULL ||
      boot_desc->memory_window_count == 0u ||
      boot_desc->memory_window_count > STM32H7_MAX_WINDOWS)
    {
      return MEM_RES(OS_CONFIG_CONFLICT);
    }

  for (i = 0u; i < boot_desc->memory_window_count; i++)
    {
      os_memory_window w = boot_desc->memory_windows[i];

      /* Cortex-M7 ITCM (0x00000000) & DTCM (0x20000000) bypass L1 D-Cache;
       * Flash (0x08000000) and AXI/D2/D3 SRAMs (>= 0x24000000) are verified
       * against live SCB & MPU hardware registers (§6.9(1) & H2).
       */
      if (w.size > 0u &&
          (w.cpu_base == 0x08000000u || w.cpu_base >= 0x24000000u))
        {
          uint8_t live_policy = OS_CACHE_POLICY_NONE;
          uint16_t live_line = 0u;
          OS_TRY(stm32h7_query_sram_cache_policy(
              w.cpu_base, w.size, &live_policy, &live_line));
          w.cache_policy = live_policy;
          w.cache_line_bytes = live_line;
        }
      else
        {
          w.cache_policy = OS_CACHE_POLICY_NONE;
          w.cache_line_bytes = 0u;
        }

      g_stm32h7_windows[i] = w;
    }

  g_stm32h7_bounce_pools[0] = (os_dma_bounce_pool)
  {
    .buffer = g_stm32h7_d2_bounce,
    .block_bytes = 512u,
    .block_count = 8u,
    .master_mask = STM32H7_D2_MASTERS_MASK
  };

  g_stm32h7_bounce_pools[1] = (os_dma_bounce_pool)
  {
    .buffer = g_stm32h7_d3_bounce,
    .block_bytes = 256u,
    .block_count = 2u,
    .master_mask = STM32H7_D3_MASTERS_MASK
  };

  g_stm32h7_topology = (os_memory_topology)
  {
    .windows = g_stm32h7_windows,
    .window_count = boot_desc->memory_window_count,
    .cache_ops = &g_stm32h7_cache_ops,
    .bounce_pools = g_stm32h7_bounce_pools,
    .bounce_pool_count = 2u
  };

  return os_dma_set_memory_topology(&g_stm32h7_topology);
}
