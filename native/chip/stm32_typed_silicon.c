#include <nuttx/arch.h>
#include <nuttx/typed/types.h>
#include <stddef.h>

#include "stm32h723xx.h"
#include <arch/chip/chip.h>
#include <arch/chip/irq.h>
#include <arch/chip/stm32h723_memory.h>
#include "../include/stm32h7_typed_silicon.h"

_Static_assert(ARMV7M_IRQ_NUMBER(SysTick_IRQn) == 15 &&
               NR_IRQS == ARMV7M_IRQ_NUMBER(TIM24_IRQn + 1),
               "H723 vector table must cover the CMSIS interrupt range");
_Static_assert(NVIC_SYSH_PRIORITY_STEP == (1 << (8 - __NVIC_PRIO_BITS)),
               "NVIC priority step must match the H723 implemented bits");
_Static_assert(H723_FLASH_BASE == D1_AXIFLASH_BASE &&
               H723_DTCM_BASE == D1_DTCMRAM_BASE &&
               H723_AXI_SRAM_BASE == D1_AXISRAM_BASE &&
               H723_SRAM1_BASE == D2_AHBSRAM1_BASE &&
               H723_SRAM2_BASE == D2_AHBSRAM2_BASE &&
               H723_SRAM4_BASE == D3_SRAM_BASE,
               "selected H723 memory windows must match the device header");

#define SILICON_RESULT(c) ((os_result){(c), OS_DOMAIN_PLATFORM, 0, 0})

os_result stm32h7_typed_silicon_identify(uint32_t *platform_id,
                                          uint16_t *revision_id)
{
  uint32_t idcode;
  uint32_t device;
  uint16_t revision;

  if (platform_id == NULL || revision_id == NULL)
    {
      return SILICON_RESULT(OS_INVALID_ARGUMENT);
    }

  idcode = DBGMCU->IDCODE;
  device = (idcode & DBGMCU_IDCODE_DEV_ID_Msk) >> DBGMCU_IDCODE_DEV_ID_Pos;
  revision = (uint16_t)((idcode & DBGMCU_IDCODE_REV_ID_Msk) >>
                        DBGMCU_IDCODE_REV_ID_Pos);
  if (device != STM32H7_TYPED_H723_SILICON_PLATFORM_ID)
    {
      return SILICON_RESULT(OS_UNSUPPORTED);
    }

  switch (revision)
    {
      case 0x1000: /* H723 revision A */
      case 0x1001: /* H723 revision Z */
        *platform_id = device;
        *revision_id = revision;
        return SILICON_RESULT(OS_OK);
      default:
        return SILICON_RESULT(OS_UNSUPPORTED);
    }
}
