#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_DMA_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_DMA_H

#include <stdbool.h>
#include <stdint.h>
#include <nuttx/typed/types.h>

typedef struct stm32h7_dma_channel stm32h7_dma_channel;
typedef void (*stm32h7_dma_event_cb)(void *arg, bool transfer_error);

/* Start a DMA stream transfer on a session-reserved `stm32h7_dma_channel` */

os_result stm32h7_dma_start(stm32h7_dma_channel *ch,
                            uintptr_t periph_addr,
                            uintptr_t mem_addr,
                            uint32_t length,
                            stm32h7_dma_event_cb on_event,
                            void *cb_arg);

void stm32h7_dma_abort_async(stm32h7_dma_channel *ch);
bool stm32h7_dma_is_settled(stm32h7_dma_channel *ch);
uint32_t stm32h7_dma_remaining(const stm32h7_dma_channel *ch);
void stm32h7_dma_mark_inactive(stm32h7_dma_channel *ch);

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_DMA_H */
