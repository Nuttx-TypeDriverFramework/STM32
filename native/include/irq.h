#ifndef __MODULES_ST_STM32H7_INCLUDE_IRQ_H
#define __MODULES_ST_STM32H7_INCLUDE_IRQ_H

#include <arch/armv7-m/irq_number.h>
#include <generated/typed/stm32h7_config.h>

#ifndef DT_STM32H7_EXT_IRQ_COUNT
#  define DT_STM32H7_EXT_IRQ_COUNT 164
#endif

#define NR_IRQS ARMV7M_IRQ_NUMBER(DT_STM32H7_EXT_IRQ_COUNT)

#endif /* __MODULES_ST_STM32H7_INCLUDE_IRQ_H */
