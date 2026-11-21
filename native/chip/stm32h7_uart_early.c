/* Polling output between clock startup and the typed USART1 owner. */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <arch/board/ics_h723_uart_private.h>
#include <arch/chip/stm32h7_uart_early.h>

#include "arm_internal.h"
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_usart.h"

/* Allow at least two 8N1 frames without depending on a running timer. */
#define POLL_LIMIT ((DT_ICS_H723_CPU_HZ / DT_ICS_H723_UART_BAUDRATE + 1u) * 20u)

enum early_uart_state
{
  EARLY_UART_OFF,
  EARLY_UART_ACTIVE,
  EARLY_UART_RELEASED
};

static volatile enum early_uart_state g_early_uart;

void stm32h7_uart_early_initialize(void)
{
  uint64_t hz;
  uint32_t divisor;

  if (g_early_uart != EARLY_UART_OFF)
    {
      return;
    }

  if (ics_h723_uart_clock_observe(&hz).code != OS_OK)
    {
      return;
    }
  divisor = __LL_USART_DIV_SAMPLING16((uint32_t)hz, LL_USART_PRESCALER_DIV1,
                                      DT_ICS_H723_UART_BAUDRATE);
  if (divisor < 16u || divisor > 65535u)
    {
      return;
    }

  /* Drop any RX, DMA or IRQ settings inherited from a bootloader. */
  DT_ICS_H723_UART_FORCE_RESET();
  DT_ICS_H723_UART_RELEASE_RESET();
  ics_h723_uart_configure_pins(DT_ICS_H723_UART_TX_MASK);
  WRITE_REG(DT_ICS_H723_UART_INSTANCE->BRR, divisor);
  LL_USART_SetTransferDirection(DT_ICS_H723_UART_INSTANCE, LL_USART_DIRECTION_TX);
  LL_USART_Enable(DT_ICS_H723_UART_INSTANCE);
  g_early_uart = EARLY_UART_ACTIVE;
}

void arm_lowputc(char ch)
{
  uint32_t i;

  for (i = 0; i < POLL_LIMIT && g_early_uart == EARLY_UART_ACTIVE; i++)
    {
      if (LL_USART_IsActiveFlag_TXE_TXFNF(DT_ICS_H723_UART_INSTANCE))
        {
          /* Recheck ownership and TXE together on this single-core MCU. */
          uint32_t mask = __get_PRIMASK();
          __disable_irq();
          if (g_early_uart == EARLY_UART_ACTIVE &&
              LL_USART_IsActiveFlag_TXE_TXFNF(DT_ICS_H723_UART_INSTANCE))
            {
              LL_USART_TransmitData8(DT_ICS_H723_UART_INSTANCE, (uint8_t)ch);
              __set_PRIMASK(mask);
              return;
            }

          __set_PRIMASK(mask);
        }
    }
}

void up_putc(int ch)
{
  arm_lowputc((char)ch);
}

void stm32h7_uart_early_release(void)
{
  uint32_t mask = __get_PRIMASK();
  enum early_uart_state previous;
  uint32_t i;

  __disable_irq();
  previous = g_early_uart;
  g_early_uart = EARLY_UART_RELEASED;
  __set_PRIMASK(mask);
  if (previous == EARLY_UART_ACTIVE)
    {
      for (i = 0; i < POLL_LIMIT && !LL_USART_IsActiveFlag_TC(DT_ICS_H723_UART_INSTANCE); i++)
        {
        }

      LL_USART_Disable(DT_ICS_H723_UART_INSTANCE);
    }
}
