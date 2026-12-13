find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_executable(decimal_tests
  bigint_bits.cc
  bigint_conv.cc
  bigint_core.cc
  bigint_ctor.cc
  bigint_div.cc
  bigint_math.cc
  bigint_mod.cc
  math_context.cc
  decimal_conv.cc
  decimal_core.cc
  decimal_ctor.cc
  decimal_div.cc
  decimal_math.cc
  decimal_round.cc
  intrinsics.cc
  jarray.cc
  mutable_math.cc
  mutable_store.cc
  round_mode.cc
  sieve.cc
  signed_mutable.cc)
target_link_libraries(decimal_tests PRIVATE decimal::decimal GTest::gtest_main)
gtest_discover_tests(decimal_tests)

# Keep the different inline implementations in separate executables.
add_executable(decimal_portable_tests intrinsics.cc)
target_link_libraries(decimal_portable_tests PRIVATE decimal::decimal GTest::gtest_main)
target_compile_definitions(decimal_portable_tests PRIVATE DECIMAL_DISABLE_INTRINSICS=1)
gtest_discover_tests(decimal_portable_tests TEST_PREFIX "Portable.")

option(DECIMAL_ENABLE_COVERAGE "Check decimal.h function coverage with Clang and LLVM" OFF)
if(DECIMAL_ENABLE_COVERAGE)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "DECIMAL_ENABLE_COVERAGE requires Clang or AppleClang")
  endif()
  get_filename_component(compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
  find_program(LLVM_PROFDATA llvm-profdata HINTS "${compiler_dir}")
  find_program(LLVM_COV llvm-cov HINTS "${compiler_dir}")
  if(NOT LLVM_PROFDATA OR NOT LLVM_COV)
    message(FATAL_ERROR "Install llvm-profdata and llvm-cov matching the compiler")
  endif()

  target_compile_options(decimal_tests PRIVATE -O0 -fprofile-instr-generate -fcoverage-mapping)
  target_link_options(decimal_tests PRIVATE -fprofile-instr-generate)
  add_custom_target(check_coverage
    COMMAND sh "${CMAKE_CURRENT_LIST_DIR}/coverage.sh"
            "$<TARGET_FILE:decimal_tests>" "${PROJECT_SOURCE_DIR}/include/decimal/decimal.h"
            "${LLVM_PROFDATA}" "${LLVM_COV}"
    DEPENDS decimal_tests VERBATIM USES_TERMINAL)
endif()
