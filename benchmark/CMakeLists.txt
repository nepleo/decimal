find_package(benchmark CONFIG REQUIRED)

add_executable(decimal_benchmarks decimal.cc)
target_link_libraries(decimal_benchmarks PRIVATE decimal::decimal benchmark::benchmark)

if(DECIMAL_BUILD_TESTS)
  add_test(NAME benchmark.smoke COMMAND decimal_benchmarks --benchmark_min_time=0.001)
  set_tests_properties(benchmark.smoke PROPERTIES FAIL_REGULAR_EXPRESSION "ERROR OCCURRED")
endif()
