/* STM32H7 flat physical DMA & D-Cache memory topology registration */
#include <nuttx/config.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/init.h>
#include <nuttx/typed/platform.h>
#include <arch/chip/stm32h7_cache.h>
#include <arch/chip/stm32h7_variant.h>

#include <stddef.h>
#include <stdint.h>

#define STM32H7_MAX_WINDOWS 8u
#define STM32H7_DMA12_MASK  ((UINT32_C(1) << STM32H7_DMA1_MASTER_ID) | \
                             (UINT32_C(1) << STM32H7_DMA2_MASTER_ID))
#define MEM_RES(c)          ((os_result){ (c), OS_DOMAIN_MEMORY, 0u, 0u })

static os_memory_window g_stm32h7_windows[STM32H7_MAX_WINDOWS];
static os_memory_topology g_stm32h7_topology;

static os_result stm32h7_memory_sys_init(const os_platform_boot_desc *boot)
{
  const stm32h7_memory_region *regions;
  size_t count = 0u;
  size_t i;

  (void)boot;
  regions = stm32h7_variant_memory_map(&count);
  if (regions == NULL || count == 0u || count > STM32H7_MAX_WINDOWS)
    {
      return MEM_RES(OS_CONFIG_CONFLICT);
    }

  for (i = 0u; i < count; i++)
    {
      const stm32h7_memory_region *r = &regions[i];
      uint8_t policy = OS_CACHE_POLICY_NONE;
      uint16_t line_bytes = 0u;

      if (r->cacheable_sram != 0u)
        {
          OS_TRY(stm32h7_query_sram_cache_policy(r->base, r->bytes, &policy,
                                                 &line_bytes));
        }

      g_stm32h7_windows[i] = (os_memory_window)
      {
        .cpu_base = r->base,
        .dma_base = r->base,
        .size = r->bytes,
        .master_mask = r->dma12_reachable != 0u ? STM32H7_DMA12_MASK : 0u,
        .access = r->access,
        .cache_policy = policy,
        .cache_line_bytes = line_bytes
      };
    }

  g_stm32h7_topology.windows = g_stm32h7_windows;
  g_stm32h7_topology.window_count = (uint32_t)count;
  g_stm32h7_topology.cache_ops = &g_stm32h7_cache_ops;
  g_stm32h7_topology.bounce_pool = NULL;
  return os_dma_set_memory_topology(&g_stm32h7_topology);
}
OS_SYS_INIT(stm32h7_memory_init, stm32h7_memory_sys_init,
            OS_INIT_LEVEL_SOC_CORE, 10);
