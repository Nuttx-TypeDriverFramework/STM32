/* The linker selects the initial heap; typed boot admits later regions. */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/board.h>
#include <arch/board/board.h>
#include <stdint.h>
#include <string.h>

#include "arm_internal.h"

extern uint8_t __ram_end[];

void up_allocate_heap(void **heap_start, size_t *heap_size)
{
  uintptr_t start = (uintptr_t)_ebss + CONFIG_IDLETHREAD_STACKSIZE;

  board_autoled_on(LED_HEAPALLOCATE);
  *heap_start = (void *)start;
  *heap_size = (uintptr_t)__ram_end - start;
#ifdef CONFIG_HEAP_COLORATION
  memset(*heap_start, HEAP_COLOR, *heap_size);
#endif
}

#if CONFIG_MM_REGIONS > 1
void arm_addregion(void)
{
  /* External memory is admitted only after the board reports it ready. */
}
#endif
