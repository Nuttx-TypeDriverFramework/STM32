#include <nuttx/config.h>
#include <nuttx/cache.h>
#include <nuttx/arch.h>
#include <nuttx/irq.h>
#include <nuttx/typed/memory.h>
#include <arch/barriers.h>
#include "nvic.h"
#include "arm_internal.h"
#include "mpu.h"
#include <stm32h7_typed_cache.h>
#include <stm32h7_typed_master.h>
#include <stdint.h>

static bool g_hooks_registered;

static os_result stm32h7_cache_clean(os_master_id cpu,
                                     uint64_t address, uint64_t length)
{
  if (cpu != STM32H7_TYPED_CPU_MASTER_ID ||
      address > UINTPTR_MAX || length > UINTPTR_MAX - address)
    {
      return (os_result){.code = OS_INVALID_ARGUMENT,
                         .domain = OS_DOMAIN_PLATFORM};
    }

  up_clean_dcache((uintptr_t)address, (uintptr_t)(address + length));
  return (os_result){.code = OS_OK, .domain = OS_DOMAIN_PLATFORM};
}

static os_result stm32h7_cache_invalidate(os_master_id cpu,
                                          uint64_t address, uint64_t length)
{
  if (cpu != STM32H7_TYPED_CPU_MASTER_ID ||
      address > UINTPTR_MAX || length > UINTPTR_MAX - address)
    {
      return (os_result){.code = OS_INVALID_ARGUMENT,
                         .domain = OS_DOMAIN_PLATFORM};
    }

  up_invalidate_dcache((uintptr_t)address, (uintptr_t)(address + length));
  return (os_result){.code = OS_OK, .domain = OS_DOMAIN_PLATFORM};
}

static os_result stm32h7_cache_barrier(os_master_id cpu, uint32_t phase)
{
  if (cpu != STM32H7_TYPED_CPU_MASTER_ID)
    {
      return (os_result){.code = OS_INVALID_ARGUMENT,
                         .domain = OS_DOMAIN_PLATFORM};
    }

  (void)phase;
  UP_DSB();
  return (os_result){.code = OS_OK, .domain = OS_DOMAIN_PLATFORM};
}

static const os_memory_hook_ops g_cache_ops =
{
  .abi = {sizeof(os_memory_hook_ops), 1, 0},
  .id = STM32H7_TYPED_CACHE_HOOK_ID,
  .clean = stm32h7_cache_clean,
  .invalidate = stm32h7_cache_invalidate,
  .barrier = stm32h7_cache_barrier,
};

os_result stm32h7_register_cache_hooks(void)
{
  os_result result;

  if (g_hooks_registered)
    {
      return (os_result){.code = OS_OK, .domain = OS_DOMAIN_PLATFORM};
    }

  result = os_memory_register_hooks(&g_cache_ops);
  if (result.code == OS_OK)
    {
      g_hooks_registered = true;
    }

  return result;
}

bool stm32h7_cache_hooks_registered(void)
{
  return g_hooks_registered;
}

/* Report only the two default-map classes used by this first board.  An MPU
 * override requires its own decoded report facts; never report WBWA through
 * an overlapping region whose runtime attributes are not represented. */
os_result stm32h7_typed_cache_policy(uintptr_t base, size_t length,
                                     uint32_t *mode, uint32_t *line_bytes,
                                     uint32_t *hook_id)
{
  irqstate_t flags;
  uint32_t control;
  uint32_t count;
  uint32_t saved_region;
  uint32_t index;
  bool overridden = false;
  bool axi;
  bool sdram;

  if (mode == NULL || line_bytes == NULL || hook_id == NULL || length == 0 ||
      base > UINTPTR_MAX - length)
    {
      return (os_result){.code = OS_INVALID_ARGUMENT,
                         .domain = OS_DOMAIN_PLATFORM};
    }

  axi = base >= UINT32_C(0x24000000) &&
        base + length <= UINT32_C(0x24050000);
  sdram = base >= UINT32_C(0xc0000000) &&
          base + length <= UINT32_C(0xc4000000);
  if (!axi && !sdram)
    {
      return (os_result){.code = OS_UNSUPPORTED,
                         .domain = OS_DOMAIN_PLATFORM};
    }

  flags = enter_critical_section();
  control = getreg32(MPU_CTRL);
  if ((control & MPU_CTRL_ENABLE) != 0)
    {
      if ((control & MPU_CTRL_PRIVDEFENA) == 0)
        {
          leave_critical_section(flags);
          return (os_result){.code = OS_UNAVAILABLE,
                             .domain = OS_DOMAIN_PLATFORM};
        }

      count = (getreg32(MPU_TYPE) & MPU_TYPE_DREGION_MASK) >>
              MPU_TYPE_DREGION_SHIFT;
      if (count > 16)
        {
          leave_critical_section(flags);
          return (os_result){.code = OS_UNAVAILABLE,
                             .domain = OS_DOMAIN_PLATFORM};
        }

      saved_region = getreg32(MPU_RNR);
      for (index = 0; index < count; index++)
        {
          uint32_t attributes;
          uint32_t shift;
          uint64_t region_base;
          uint64_t region_end;
          putreg32(index, MPU_RNR);
          attributes = getreg32(MPU_RASR);
          if ((attributes & MPU_RASR_ENABLE) == 0)
            {
              continue;
            }

          shift = ((attributes & MPU_RASR_SIZE_MASK) >>
                   MPU_RASR_SIZE_SHIFT) + 1;
          if (shift > 32)
            {
              overridden = true;
              break;
            }

          region_base = getreg32(MPU_RBAR) & MPU_RBAR_ADDR_MASK;
          region_end = region_base + (UINT64_C(1) << shift);
          if (region_base < (uint64_t)base + length &&
              (uint64_t)base < region_end)
            {
              overridden = true;
              break;
            }
        }

      putreg32(saved_region, MPU_RNR);
    }

  if (overridden)
    {
      leave_critical_section(flags);
      return (os_result){.code = OS_UNAVAILABLE,
                         .domain = OS_DOMAIN_PLATFORM};
    }

  if (sdram || (getreg32(NVIC_CFGCON) & NVIC_CFGCON_DC) == 0)
    {
      *mode = OS_CACHE_NONE;
      *line_bytes = 0;
      *hook_id = 0;
    }
  else
    {
      size_t line = up_get_dcache_linesize();
      if (line == 0 || line > UINT32_MAX || !g_hooks_registered)
        {
          leave_critical_section(flags);
          return (os_result){.code = OS_UNAVAILABLE,
                             .domain = OS_DOMAIN_PLATFORM};
        }

      *mode = (getreg32(NVIC_CACR) & NVIC_CACR_FORCEWT) != 0 ?
              OS_CACHE_WRITE_THROUGH : OS_CACHE_WRITE_BACK;
      *line_bytes = (uint32_t)line;
      *hook_id = STM32H7_TYPED_CACHE_HOOK_ID;
    }

  leave_critical_section(flags);
  return (os_result){.code = OS_OK, .domain = OS_DOMAIN_PLATFORM};
}
