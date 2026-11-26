/* Early polling USARTv3 debug output & emergency panic console handoff */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/init.h>
#include <nuttx/irq.h>
#include <nuttx/sched.h>
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/stm32h7_variant.h>
#include <generated/typed/stm32h7_config.h>

#include <stdbool.h>
#include <stdint.h>
#include "stm32h7_cmsis.h"
#include "stm32h7xx_ll_usart.h"

enum early_uart_state
{
  EARLY_UART_OFF = 0,
  EARLY_UART_ACTIVE,
  EARLY_UART_HANDED_OFF
};

static volatile enum early_uart_state g_early_state;
static USART_TypeDef *g_console_regs;
static uint32_t g_poll_limit;

static bool emergency_poll_allowed(enum early_uart_state st)
{
  return st != EARLY_UART_OFF;
}

void stm32h7_early_uart_init(void)
{
#if defined(DT_STM32H7_EARLY_CONSOLE_ENABLED) && DT_STM32H7_EARLY_CONSOLE_ENABLED
  GPIO_InitTypeDef gpio_init = DT_STM32H7_EARLY_CONSOLE_TX_GPIO_INIT;
  uint32_t ker_hz;
  uint32_t div;

  if (g_early_state != EARLY_UART_OFF || DT_STM32H7_EARLY_CONSOLE_BAUD == 0u)
    {
      return;
    }

  if (!stm32h7_ll_bus_clock_control(DT_STM32H7_EARLY_CONSOLE_LL_BUS_GROUP,
                                    DT_STM32H7_EARLY_CONSOLE_LL_BUS_PERIPH,
                                    true, true))
    {
      return;
    }

  ker_hz = stm32h7_periph_clock_hz(DT_STM32H7_EARLY_CONSOLE_HAL_PERIPH_CLK);
  if (ker_hz == 0u)
    {
      return;
    }

  div = __LL_USART_DIV_SAMPLING16(ker_hz, LL_USART_PRESCALER_DIV1,
                                  DT_STM32H7_EARLY_CONSOLE_BAUD);
  if (div < 16u || div > 65535u)
    {
      return;
    }

  (void)stm32h7_ll_bus_clock_control(STM32H7_LL_BUS_AHB4_GRP1,
                                     DT_STM32H7_EARLY_CONSOLE_TX_AHB4_PERIPH,
                                     true, false);
  HAL_GPIO_Init(DT_STM32H7_EARLY_CONSOLE_TX_GPIO_PORT, &gpio_init);

  g_poll_limit =
      (stm32h7_variant_core_clock_hz() / DT_STM32H7_EARLY_CONSOLE_BAUD + 1u) *
      24u;
  g_console_regs = DT_STM32H7_EARLY_CONSOLE_INSTANCE;

  /* LL used for stateless pre-OS polling console before HAL_UART_Init owns it */
  LL_USART_ConfigCharacter(g_console_regs, LL_USART_DATAWIDTH_8B,
                           LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
  LL_USART_SetBaudRate(g_console_regs, ker_hz, LL_USART_PRESCALER_DIV1,
                       LL_USART_OVERSAMPLING_16,
                       DT_STM32H7_EARLY_CONSOLE_BAUD);
  LL_USART_SetTransferDirection(g_console_regs, LL_USART_DIRECTION_TX);
  LL_USART_Enable(g_console_regs);
  g_early_state = EARLY_UART_ACTIVE;
#endif
}

void arm_lowputc(char ch)
{
  uint32_t i;

  if (g_console_regs == NULL)
    {
      return;
    }

  /* LL used for lockless pre-Stage-60 and ISR/PANIC emergency character output */
  for (i = 0u; i < g_poll_limit; i++)
    {
      enum early_uart_state st = g_early_state;
      if (!emergency_poll_allowed(st))
        {
          return;
        }

      if (LL_USART_IsActiveFlag_TXE_TXFNF(g_console_regs))
        {
          uint32_t primask = __get_PRIMASK();
          __disable_irq();
          st = g_early_state;
          if (!emergency_poll_allowed(st))
            {
              __set_PRIMASK(primask);
              return;
            }

          if (st == EARLY_UART_HANDED_OFF &&
              (!LL_USART_IsEnabled(g_console_regs) ||
               (LL_USART_GetTransferDirection(g_console_regs) &
                LL_USART_DIRECTION_TX) == 0u))
            {
              __set_PRIMASK(primask);
              return;
            }

          if (LL_USART_IsActiveFlag_TXE_TXFNF(g_console_regs))
            {
              LL_USART_TransmitData8(g_console_regs, (uint8_t)ch);
              __set_PRIMASK(primask);
              return;
            }

          __set_PRIMASK(primask);
        }
    }
}

void up_putc(int ch)
{
  arm_lowputc((char)ch);
}

/* Satisfy upstream arm_initialize.c when CONFIG_DEV_CONSOLE=y without
 * modifying common arch/; /dev/console is registered by os_console_early_initialize
 * and handed off at Stage 60 to os_console_service.
 */
void arm_serialinit(void)
{
}

void stm32h7_early_uart_release(uintptr_t reg_base)
{
  uint32_t primask;
  enum early_uart_state prev;
  uint32_t i;

  if (g_console_regs == NULL || reg_base != (uintptr_t)g_console_regs)
    {
      return;
    }

  primask = __get_PRIMASK();
  __disable_irq();
  prev = g_early_state;
  g_early_state = EARLY_UART_OFF;
  __set_PRIMASK(primask);

  /* Drain final early shift-register byte before HAL_UART_Init reconfigures UE */
  if (prev == EARLY_UART_ACTIVE)
    {
      for (i = 0u;
           i < g_poll_limit && !LL_USART_IsActiveFlag_TC(g_console_regs);
           i++)
        {
        }

      LL_USART_Disable(g_console_regs);
    }
}

void stm32h7_early_uart_notify_driver_active(uintptr_t reg_base, bool active)
{
  uint32_t primask;

  if (g_console_regs == NULL || reg_base != (uintptr_t)g_console_regs)
    {
      return;
    }

  primask = __get_PRIMASK();
  __disable_irq();
  g_early_state = active ? EARLY_UART_HANDED_OFF : EARLY_UART_OFF;
  __set_PRIMASK(primask);
}

void stm32h7_early_uart_release_bus_clock(uint8_t bus_group,
                                          uint32_t ll_bus_periph)
{
#if defined(DT_STM32H7_EARLY_CONSOLE_ENABLED) && DT_STM32H7_EARLY_CONSOLE_ENABLED
  if (bus_group == DT_STM32H7_EARLY_CONSOLE_LL_BUS_GROUP &&
      (ll_bus_periph & DT_STM32H7_EARLY_CONSOLE_LL_BUS_PERIPH) != 0u)
    {
      stm32h7_early_uart_release((uintptr_t)DT_STM32H7_EARLY_CONSOLE_INSTANCE);
    }
#else
  (void)bus_group;
  (void)ll_bus_periph;
#endif
}
