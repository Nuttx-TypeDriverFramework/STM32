#pragma once

#include <arch/armv7-m/irq_number.h>

/* The last H723 external interrupt is CMSIS TIM24_IRQn. */
#define NR_IRQS ARMV7M_IRQ_NUMBER(163)
