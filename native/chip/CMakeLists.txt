if(CONFIG_TYPED_DRIVER_FRAMEWORK)
  foreach(_legacy_uart_owner CONFIG_DEV_CONSOLE CONFIG_STANDARD_SERIAL
                             CONFIG_SERIAL_CONSOLE
                             CONFIG_USART1_SERIAL_CONSOLE
                             CONFIG_USART1_SERIALDRIVER)
    if(${_legacy_uart_owner})
      message(FATAL_ERROR
        "H723 typed USART1 requires the legacy serial/console owner disabled: ${_legacy_uart_owner}")
    endif()
  endforeach()
endif()

target_sources(arch PRIVATE
  stm32h7_start.c
  stm32_allocateheap.c
  stm32_typed_cpu_master.c
  stm32_typed_cache.c
  stm32_typed_silicon.c)
target_include_directories(arch PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../include")
set(_cmsis "${CMAKE_CURRENT_LIST_DIR}/../../hal/CMSIS")
set_source_files_properties(
  "${CMAKE_CURRENT_LIST_DIR}/stm32_typed_silicon.c"
  TARGET_DIRECTORY arch PROPERTIES
  INCLUDE_DIRECTORIES "${_cmsis}/Core/Include;${_cmsis}/Device/ST/STM32H7xx/Include")

set(_h723_hal "${CMAKE_CURRENT_LIST_DIR}/../../hal/STM32H7xx_HAL_Driver")
set(_h723_hal_sources
  "${CMAKE_CURRENT_LIST_DIR}/stm32h7_clock.c"
  "${CMAKE_CURRENT_LIST_DIR}/stm32h723_clock.c"
  "${_cmsis}/Device/ST/STM32H7xx/Source/Templates/system_stm32h7xx.c"
  "${_h723_hal}/Src/stm32h7xx_hal_rcc.c")

if(CONFIG_TYPED_DRIVER_FRAMEWORK AND NUTTX_SELECTED_MANUAL_CONFIG AND
   CONFIG_STM32_HAVE_USART1)
  list(APPEND _h723_hal_sources
    "${CMAKE_CURRENT_LIST_DIR}/stm32h7_uart_early.c"
    "${CMAKE_CURRENT_LIST_DIR}/typed/stm32h7_uart_typed.c"
    "${_h723_hal}/Src/stm32h7xx_hal_uart.c"
    "${_h723_hal}/Src/stm32h7xx_hal_dma.c"
    "${_h723_hal}/Src/stm32h7xx_hal_gpio.c"
    "${_h723_hal}/Src/stm32h7xx_hal_cortex.c"
    "${_h723_hal}/Src/stm32h7xx_hal_rcc_ex.c")
else()
  target_sources(arch PRIVATE stm32_console_stub.c)
endif()
target_sources(arch PRIVATE ${_h723_hal_sources})
target_include_directories(arch PRIVATE
  "${CMAKE_CURRENT_LIST_DIR}/typed"
  "${_h723_hal}/Inc"
  "${_cmsis}/Core/Include"
  "${_cmsis}/Device/ST/STM32H7xx/Include")
set_source_files_properties(${_h723_hal_sources} TARGET_DIRECTORY arch PROPERTIES
  COMPILE_DEFINITIONS "STM32H723xx;USE_HAL_DRIVER"
  COMPILE_OPTIONS "-ffunction-sections;-fdata-sections")

# The NuttX arch target is the single compile owner for selected SoC units.
add_library(Stm32H7::Native ALIAS arch)
