#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_GPIO_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_GPIO_H

#include <arch/chip/stm32h7_variant.h>
#include <nuttx/typed/provider.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_HAL_DRIVER

typedef struct stm32h7_pin_hw_entry
{
  GPIO_TypeDef *port;
  uint32_t pin_mask;
  uint32_t port_index;
  uint32_t pin_id;
  uint32_t mode;
  uint32_t pull;
  uint32_t speed;
  uint32_t alternate;
  bool analog_switch;
} stm32h7_pin_hw_entry;

struct stm32h7_gpio_config
{
  const stm32h7_pin_hw_entry *entries;
  uint32_t entry_count;
};

OS_PIN_PROVIDER_DECLARE(stm32h7_gpio, struct stm32h7_gpio_config);

os_result stm32h7_gpio_claim_early_pin(const stm32h7_pin_hw_entry *entry);
void stm32h7_gpio_release_early_pin(uint32_t port_index, uint32_t pin_mask);
void stm32h7_gpio_write_pin(const stm32h7_pin_hw_entry *entry, bool high);
GPIO_TypeDef *stm32h7_gpio_port_by_index(uint32_t port_index);
os_result stm32h7_gpio_write_claimed_pin(uint32_t port_index,
                                         uint32_t line,
                                         bool high);
os_result stm32h7_gpio_read_claimed_pin(uint32_t port_index,
                                        uint32_t line,
                                        bool *out_high);
os_result stm32h7_gpio_set_claimed_pin_open_drain(uint32_t port_index,
                                                  uint32_t line,
                                                  bool open_drain);

typedef enum stm32h7_exti_edge
{
  STM32H7_EXTI_RISING  = 1u,
  STM32H7_EXTI_FALLING = 2u,
  STM32H7_EXTI_BOTH    = 3u
} stm32h7_exti_edge;

typedef void (*stm32h7_exti_cb_t)(uint32_t line, void *arg);

os_result stm32h7_gpio_exti_attach(uint32_t port_index,
                                   uint32_t line,
                                   stm32h7_exti_edge edge,
                                   uint8_t irq_priority,
                                   stm32h7_exti_cb_t cb,
                                   void *arg);
void stm32h7_gpio_exti_detach(uint32_t port_index, uint32_t line);

#endif /* USE_HAL_DRIVER */

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_GPIO_H */
