cmake_minimum_required(VERSION 3.16...3.31)

project(decimal VERSION 0.1.0 LANGUAGES CXX)
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
  message(FATAL_ERROR "decimal requires GCC or Clang")
endif()

option(DECIMAL_BUILD_TESTS "Build GoogleTest tests" OFF)
option(DECIMAL_BUILD_BENCHMARKS "Build Google Benchmark for decimal" OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  option(DECIMAL_INSTALL "Install headers and CMake package" ON)
else()
  option(DECIMAL_INSTALL "Install headers and CMake package" OFF)
endif()

add_library(decimal INTERFACE)
add_library(decimal::decimal ALIAS decimal)
target_compile_features(decimal INTERFACE cxx_std_17)
target_include_directories(decimal INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")

if(DECIMAL_INSTALL)
  include(GNUInstallDirs)
  include(CMakePackageConfigHelpers)
  set(DECIMAL_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/decimal")

  install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
  install(TARGETS decimal EXPORT decimalTargets INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
  install(EXPORT decimalTargets NAMESPACE decimal:: DESTINATION "${DECIMAL_INSTALL_CMAKEDIR}")

  configure_package_config_file(
    cmake/decimalConfig.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/decimalConfig.cmake"
    INSTALL_DESTINATION "${DECIMAL_INSTALL_CMAKEDIR}")
  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/decimalConfigVersion.cmake"
    COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/decimalConfig.cmake"
                "${CMAKE_CURRENT_BINARY_DIR}/decimalConfigVersion.cmake"
          DESTINATION "${DECIMAL_INSTALL_CMAKEDIR}")
  install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/decimal" RENAME copyright)
endif()

if(DECIMAL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if(DECIMAL_BUILD_BENCHMARKS)
  add_subdirectory(benchmark)
endif()
