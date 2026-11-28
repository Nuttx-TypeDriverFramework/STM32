/* STM32H7 multi-master DMA & live MPU/SCB cache-policy topology registration */
#include <nuttx/config.h>
#include <nuttx/typed/dma.h>
#include <nuttx/typed/platform.h>
#include <arch/chip/stm32h7_cache.h>
#include <arch/chip/stm32h7_variant.h>

#include <stddef.h>
#include <stdint.h>

#define STM32H7_MAX_WINDOWS 64u
#define MEM_RES(c)          ((os_result){ (c), OS_DOMAIN_MEMORY, 0u, 0u })

#define STM32H7_AXI_MASTERS_MASK \
  ((UINT64_C(1) << STM32H7_DMA1_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_DMA2_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_MDMA_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_SDMMC1_IDMA_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_SDMMC2_IDMA_MASTER_ID) | \
   (UINT64_C(1) << STM32H7_ETH_DMA_MASTER_ID))

/* ADR-005 §1 & §3.2: All-Cacheable bounce pool in standard AXI SRAM (.bss),
 * isolated on 32B cache-line boundaries with explicit D-Cache Clean/Invalidate.
 */
_Alignas(STM32H7_DCACHE_LINE_BYTES)
static uint8_t g_stm32h7_axi_bounce[4096u];

static os_memory_window g_stm32h7_windows[STM32H7_MAX_WINDOWS];
static uint32_t g_stm32h7_window_count;
static os_dma_bounce_pool g_stm32h7_bounce_pools[1];
static os_memory_topology g_stm32h7_topology;

static os_result stm32h7_apply_memory_windows(const os_memory_window *windows,
                                              uint32_t window_count)
{
  uint8_t live_policies[STM32H7_MAX_WINDOWS];
  uint16_t live_lines[STM32H7_MAX_WINDOWS];
  uint32_t i;

  if (windows == NULL || window_count == 0u ||
      window_count > STM32H7_MAX_WINDOWS)
    {
      return MEM_RES(OS_CONFIG_CONFLICT);
    }

  for (i = 0u; i < window_count; i++)
    {
      const os_memory_window *w = &windows[i];

      /* Cortex-M7 ITCM (0x00000000) & DTCM (0x20000000) bypass L1 D-Cache.
       * Flash (0x08000000), on-chip SRAMs (>= 0x24000000), and any declared
       * external memory windows (e.g. OCTOSPI1 0x90000000 / FMC 0xC0000000..0xD1FFFFFF)
       * are inspected purely via SCB & MPU control registers without touching
       * the window's address space, so uninitialized external controllers
       * guarded by MPU Region 0 never fault.
       */
      if (w->size > 0u &&
          (w->cpu_base == 0x08000000u || w->cpu_base >= 0x24000000u))
        {
          uint8_t live_policy = OS_CACHE_POLICY_NONE;
          uint16_t live_line = 0u;
          OS_TRY(stm32h7_query_sram_cache_policy(
              w->cpu_base, w->size, &live_policy, &live_line));
          live_policies[i] = live_policy;
          live_lines[i] = live_line;
        }
      else
        {
          live_policies[i] = OS_CACHE_POLICY_NONE;
          live_lines[i] = 0u;
        }
    }

  for (i = 0u; i < window_count; i++)
    {
      os_memory_window w = windows[i];
      w.cache_policy = live_policies[i];
      w.cache_line_bytes = live_lines[i];
      g_stm32h7_windows[i] = w;
    }

  g_stm32h7_window_count = window_count;
  g_stm32h7_bounce_pools[0] = (os_dma_bounce_pool)
  {
    .buffer = g_stm32h7_axi_bounce,
    .block_bytes = 512u,
    .block_count = 8u,
    .master_mask = STM32H7_AXI_MASTERS_MASK
  };

  g_stm32h7_topology = (os_memory_topology)
  {
    .windows = g_stm32h7_windows,
    .window_count = window_count,
    .cache_ops = &g_stm32h7_cache_ops,
    .bounce_pools = g_stm32h7_bounce_pools,
    .bounce_pool_count = 1u
  };

  return os_dma_set_memory_topology(&g_stm32h7_topology);
}

os_result stm32h7_memory_refresh_live_policy(void)
{
  if (g_stm32h7_window_count == 0u)
    {
      return MEM_RES(OS_INVALID_CONTEXT);
    }

  return stm32h7_apply_memory_windows(g_stm32h7_windows,
                                      g_stm32h7_window_count);
}

os_result stm32h7_memory_initialize(const os_platform_boot_desc *boot_desc)
{
  if (boot_desc == NULL ||
      boot_desc->memory_windows == NULL ||
      boot_desc->memory_window_count == 0u ||
      boot_desc->memory_window_count > STM32H7_MAX_WINDOWS)
    {
      return MEM_RES(OS_CONFIG_CONFLICT);
    }

  os_platform_set_memory_sync_hook(stm32h7_apply_memory_windows);
  return stm32h7_apply_memory_windows(boot_desc->memory_windows,
                                      boot_desc->memory_window_count);
}
