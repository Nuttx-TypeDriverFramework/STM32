#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_PWM_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_PWM_H

#include <nuttx/typed/driver.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct stm32h7_pwm_driver_config
{
  uint8_t channel; /* 1..4 */
};

typedef struct stm32h7_pwm_priv_storage
{
  _Alignas(8) uint8_t opaque[64];
} stm32h7_pwm_priv_storage;

OS_DRIVER_DECLARE(stm32h7_pwm_driver, struct stm32h7_pwm_driver_config);

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_PWM_H */
