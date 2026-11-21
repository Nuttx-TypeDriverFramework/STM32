#ifndef __STM32H7_TYPED_SILICON_H
#define __STM32H7_TYPED_SILICON_H

#include <nuttx/typed/types.h>
#include <stdint.h>

/* The catalog ID is the readable STM32 DBGMCU device ID, not product_id. */
#define STM32H7_TYPED_H723_SILICON_PLATFORM_ID 0x0483u
#define STM32H7_TYPED_H723_FLASH_BYTES UINT64_C(1048576)

os_result stm32h7_typed_silicon_identify(uint32_t *platform_id,
                                          uint16_t *revision_id);

#endif
