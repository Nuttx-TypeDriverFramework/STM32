target_sources(board PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/stm32h7xx_hal_fdcan.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/stm32h7xx_hal_gpio.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/stm32h7xx_hal_cortex.c
)
target_include_directories(board PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Inc)