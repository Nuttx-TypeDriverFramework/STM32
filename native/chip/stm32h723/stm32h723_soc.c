/* STM32H723 silicon ID (via ST HAL) and RM0468 bus-matrix memory map */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/typed/dma.h>
#ifdef CONFIG_TYPED_DRIVER_FRAMEWORK
#  include <nuttx/typed/init.h>
#endif
#include <arch/chip/chip.h>
#include <arch/chip/irq.h>
#include <arch/chip/stm32h7_variant.h>
#include <generated/typed/stm32h7_config.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32h7_cmsis.h"

#define H723_SILICON_DEV_ID 0x0483u
#ifdef DT_STM32H7_FLASH_BYTES
#  define H723_FLASH_BYTES  ((size_t)DT_STM32H7_FLASH_BYTES)
#elif defined(CONFIG_FLASH_SIZE)
#  define H723_FLASH_BYTES  ((size_t)CONFIG_FLASH_SIZE)
#else
#  define H723_FLASH_BYTES  (1024u * 1024u)
#endif
#define H723_SOC_RES(c)     ((os_result){ (c), OS_DOMAIN_PLATFORM, 0u, 0u })

_Static_assert(STM32H7_DCACHE_LINE_BYTES == __SCB_DCACHE_LINE_SIZE,
               "STM32H723 cache line must match CMSIS");
_Static_assert(NVIC_SYSH_PRIORITY_STEP == (1 << (8 - __NVIC_PRIO_BITS)),
               "STM32H723 NVIC priority step must match __NVIC_PRIO_BITS");

/* RM0468 Table 6 bus-matrix memory windows:
 * - D1 AXI Flash (0x08000000) is readable by DMA1/DMA2 via D2-to-D1 AHB-to-AXI
 *   bridge (`OS_MEMORY_ACCESS_READ`, `dma12_reachable = 1u`), enabling zero-copy
 *   DMA TX from `.rodata` while rejecting DMA RX writes into Flash.
 * - DTCM (0x20000000) & ITCM (0x00000000) are CPU-local (`dma12_reachable = 0u`).
 */
static const stm32h7_memory_region k_h723_memory_regions[] =
{
  { D1_AXIFLASH_BASE, H723_FLASH_BYTES, OS_MEMORY_ACCESS_READ, 1u, 0u },
  { D1_AXISRAM_BASE,  320u * 1024u,     OS_MEMORY_ACCESS_RW,   1u, 1u },
  { D2_AHBSRAM1_BASE,  16u * 1024u,     OS_MEMORY_ACCESS_RW,   1u, 1u },
  { D2_AHBSRAM2_BASE,  16u * 1024u,     OS_MEMORY_ACCESS_RW,   1u, 1u },
  { D3_SRAM_BASE,      16u * 1024u,     OS_MEMORY_ACCESS_RW,   1u, 1u },
  { D1_DTCMRAM_BASE,  128u * 1024u,     OS_MEMORY_ACCESS_RW,   0u, 0u },
  { D1_ITCMRAM_BASE,   64u * 1024u,     OS_MEMORY_ACCESS_RW,   0u, 0u }
};

os_result stm32h7_variant_silicon_identify(uint32_t *out_dev_id,
                                           uint16_t *out_rev_id)
{
  uint32_t dev;
  uint16_t rev;

  if (out_dev_id == NULL || out_rev_id == NULL)
    {
      return H723_SOC_RES(OS_INVALID_ARGUMENT);
    }

  dev = HAL_GetDEVID();
  rev = (uint16_t)HAL_GetREVID();
  if (dev != H723_SILICON_DEV_ID)
    {
      return H723_SOC_RES(OS_UNSUPPORTED);
    }

  *out_dev_id = dev;
  *out_rev_id = rev;
  return OS_RESULT_OK;
}

const stm32h7_memory_region *stm32h7_variant_memory_map(size_t *out_count)
{
  if (out_count != NULL)
    {
      *out_count =
          sizeof(k_h723_memory_regions) / sizeof(k_h723_memory_regions[0]);
    }

  return k_h723_memory_regions;
}

#ifdef CONFIG_TYPED_DRIVER_FRAMEWORK
static os_result stm32h723_silicon_sys_init(
    const struct os_platform_boot_desc *boot)
{
  uint32_t dev_id = 0u;
  uint16_t rev_id = 0u;

  (void)boot;
  return stm32h7_variant_silicon_identify(&dev_id, &rev_id);
}
OS_SYS_INIT(stm32h723_silicon_id, stm32h723_silicon_sys_init,
            OS_INIT_LEVEL_SOC_CORE, 05);
#endif
