cmake_minimum_required(VERSION 3.20)
file(READ "${CMAKE_CURRENT_LIST_DIR}/module.json" _module_json)
string(JSON _module_version GET "${_module_json}" version)
project(Stm32H7Soc VERSION ${_module_version} LANGUAGES NONE)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
find_package(NuttxSDK 1 CONFIG REQUIRED)
nuttx_sdk_generate_package_registration(
  "${CMAKE_CURRENT_LIST_DIR}/module.json"
  "${CMAKE_CURRENT_BINARY_DIR}/Stm32H7SocRegister.cmake")

set(_module_dir "${CMAKE_INSTALL_DATADIR}/nuttx/modules/stm32h7")
set(_config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/Stm32H7Soc")
install(DIRECTORY native devicetree host hal DESTINATION "${_module_dir}"
        PATTERN "bin" EXCLUDE PATTERN "obj" EXCLUDE PATTERN "__pycache__" EXCLUDE)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/module.json" DESTINATION "${_module_dir}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Stm32H7SocRegister.cmake"
        DESTINATION "${_config_dir}")
configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Stm32H7SocConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/install/Stm32H7SocConfig.cmake"
  INSTALL_DESTINATION "${_config_dir}")
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/Stm32H7SocConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/install/Stm32H7SocConfig.cmake"
              "${CMAKE_CURRENT_BINARY_DIR}/Stm32H7SocConfigVersion.cmake"
        DESTINATION "${_config_dir}")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Stm32H7SocBuildConfig.cmake.in"
               "${CMAKE_CURRENT_BINARY_DIR}/Stm32H7SocConfig.cmake" @ONLY)
