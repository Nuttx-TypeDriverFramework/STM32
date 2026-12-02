#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_SPI_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_SPI_H

#include <arch/chip/stm32h7_dma.h>
#include <arch/chip/stm32h7_gpio.h>
#include <arch/chip/stm32h7_variant.h>
#include <nuttx/typed/driver.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_HAL_DRIVER

struct stm32h7_spi_driver_config
{
  SPI_TypeDef *instance;
  uint32_t instance_number;
  uint32_t register_base;
  uint64_t hal_periph_clk;
  stm32h7_pin_hw_entry sck_pin;
  stm32h7_pin_hw_entry miso_pin;
  stm32h7_pin_hw_entry mosi_pin;
  IRQn_Type irqn;
  uint8_t irq_priority;
  const stm32h7_dma_route_hw_config *rx_dma;
  const stm32h7_dma_route_hw_config *tx_dma;
};

OS_DRIVER_DECLARE(stm32h7_spi_driver, struct stm32h7_spi_driver_config);

#endif /* USE_HAL_DRIVER */

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_SPI_H */
