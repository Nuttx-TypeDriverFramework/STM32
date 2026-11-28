/* Early polling USARTv3 debug output & emergency panic console handoff */
#include <nuttx/config.h>
#include <nuttx/arch.h>
#include <nuttx/init.h>
#include <nuttx/irq.h>
#include <nuttx/sched.h>
#include <arch/chip/stm32h7_gpio.h>
#include <arch/chip/stm32h7_uart_early.h>
#include <arch/chip/stm32h7_variant.h>

#include <stdbool.h>
#include <stdint.h>
#include <stm32h7_cmsis.h>
#include <stm32h7xx_ll_usart.h>

enum early_uart_state
{
  EARLY_UART_OFF = 0,
  EARLY_UART_ACTIVE,
  EARLY_UART_HANDED_OFF
};

static volatile enum early_uart_state g_early_state;
static USART_TypeDef *g_console_regs;
static uint32_t g_poll_limit;
static uint8_t g_early_bus_group;
static uint32_t g_early_bus_periph;

static bool emergency_poll_allowed(enum early_uart_state st)
{
  return st != EARLY_UART_OFF;
}

void stm32h7_early_uart_init(const os_dtb_early_header *hdr)
{
  stm32h7_pin_hw_entry tx_entry;
  uintptr_t reg_base;
  uint32_t baud;
  uint8_t bus_group;
  uint32_t bus_periph;
  uint64_t hal_periph_clk;
  uint32_t port_index;
  uint32_t pin_line;
  uint32_t pin_af;
  uint32_t pin_elec;
  uint32_t ker_hz;
  uint32_t div;

  if (g_early_state != EARLY_UART_OFF || hdr == NULL ||
      (hdr->flags & OS_DTB_FLAG_EARLY_CONSOLE) == 0u ||
      hdr->console_words[0] != STM32H7_EARLY_CONSOLE_MAGIC)
    {
      return;
    }

  reg_base       = (uintptr_t)hdr->console_words[1];
  baud           = hdr->console_words[2];
  bus_group      = (uint8_t)hdr->console_words[3];
  bus_periph     = hdr->console_words[4];
  hal_periph_clk = ((uint64_t)hdr->console_words[6] << 32) |
                   (uint64_t)hdr->console_words[5];
  port_index     = hdr->console_words[7];
  pin_line       = hdr->console_words[8];
  pin_af         = hdr->console_words[9];
  pin_elec       = hdr->console_words[10];

  if (reg_base == 0u || baud == 0u || port_index >= 11u || pin_line >= 16u)
    {
      return;
    }

  if (!stm32h7_ll_bus_clock_control(bus_group, bus_periph, true, true))
    {
      return;
    }

  ker_hz = stm32h7_periph_clock_hz(hal_periph_clk);
  if (ker_hz == 0u)
    {
      return;
    }

  div = __LL_USART_DIV_SAMPLING16(ker_hz, LL_USART_PRESCALER_DIV1, baud);
  if (div < 16u || div > 65535u)
    {
      return;
    }

  /* H6: Register early console TX pin through GPIO Provider */
  tx_entry.port       = stm32h7_gpio_port_by_index(port_index);
  tx_entry.pin_mask   = 1u << pin_line;
  tx_entry.port_index = port_index;
  tx_entry.pin_id     = (port_index << 4u) | pin_line;
  tx_entry.mode          = pin_elec & 0xFFu;
  tx_entry.pull          = (pin_elec >> 8) & 0xFFu;
  tx_entry.speed         = (pin_elec >> 16) & 0xFFu;
  tx_entry.alternate     = pin_af;
  tx_entry.analog_switch = ((pin_elec >> 24) & 1u) != 0u;

  if (tx_entry.port == NULL ||
      stm32h7_gpio_claim_early_pin(&tx_entry).code != OS_OK)
    {
      return;
    }

  g_poll_limit = (stm32h7_variant_core_clock_hz() / baud + 1u) * 24u;
  g_console_regs = (USART_TypeDef *)reg_base;
  g_early_bus_group = bus_group;
  g_early_bus_periph = bus_periph;

  LL_USART_ConfigCharacter(g_console_regs, LL_USART_DATAWIDTH_8B,
                           LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
  LL_USART_SetBaudRate(g_console_regs, ker_hz, LL_USART_PRESCALER_DIV1,
                       LL_USART_OVERSAMPLING_16, baud);
  LL_USART_SetTransferDirection(g_console_regs, LL_USART_DIRECTION_TX);
  LL_USART_Enable(g_console_regs);
  g_early_state = EARLY_UART_ACTIVE;
}

void arm_lowputc(char ch)
{
  uint32_t i;

  if (g_console_regs == NULL)
    {
      return;
    }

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
  if (g_console_regs != NULL &&
      bus_group == g_early_bus_group &&
      (ll_bus_periph & g_early_bus_periph) != 0u)
    {
      stm32h7_early_uart_release((uintptr_t)g_console_regs);
    }
}
