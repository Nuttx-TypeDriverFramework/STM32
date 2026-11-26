/* Initial SRAM heap placement exported to NuttX memory manager */
#include <nuttx/config.h>
#include <nuttx/arch.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern const uintptr_t g_idle_topstack;
extern uint8_t _eram[];

void up_allocate_heap(void **heap_start, size_t *heap_size)
{
  *heap_start = (void *)g_idle_topstack;
  *heap_size = (size_t)((uintptr_t)_eram - g_idle_topstack);
#ifdef CONFIG_HEAP_COLORATION
  memset(*heap_start, HEAP_COLOR, *heap_size);
#endif
}

#if defined(CONFIG_MM_REGIONS) && (CONFIG_MM_REGIONS > 1)
void arm_addregion(void)
{
}
#endif
