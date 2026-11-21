#ifndef __STM32H7_TYPED_CACHE_H
#define __STM32H7_TYPED_CACHE_H

#include <stdbool.h>
#include <nuttx/typed/types.h>
#include <stddef.h>
#include <stdint.h>

#define STM32H7_TYPED_CACHE_HOOK_ID 1u

os_result stm32h7_register_cache_hooks(void);
bool stm32h7_cache_hooks_registered(void);
os_result stm32h7_typed_cache_policy(uintptr_t base, size_t length,
                                     uint32_t *mode, uint32_t *line_bytes,
                                     uint32_t *hook_id);

#endif
