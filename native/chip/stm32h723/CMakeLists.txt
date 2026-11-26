if(CONFIG_ARCH_CHIP_STM32H723ZG OR
   "${NUTTX_HARDWARE_CMSIS_PART_DEFINE}" STREQUAL "STM32H723xx" OR
   "${NUTTX_MODULE_SILICON_SELECTION_SYMBOL}" MATCHES "STM32H723")
  set(_h723_variant_sources
    "${CMAKE_CURRENT_LIST_DIR}/stm32h723_clock.c"
    "${CMAKE_CURRENT_LIST_DIR}/stm32h723_soc.c")
  target_sources(arch PRIVATE ${_h723_variant_sources})
  target_compile_definitions(arch PRIVATE STM32H723xx)
  set_source_files_properties(${_h723_variant_sources}
    TARGET_DIRECTORY arch PROPERTIES
    COMPILE_OPTIONS "-ffunction-sections;-fdata-sections;-Wall;-Wextra;-Werror")
endif()
