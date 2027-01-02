option(ENABLE_BENCHMARKS "Build Google Benchmark performance and allocation benchmarks." ON)

if (ENABLE_BENCHMARKS)
  include(FetchContent)

  set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_USE_BUNDLED_GTEST OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
    googlebenchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG        v1.9.1
    SYSTEM
    EXCLUDE_FROM_ALL
  )

  FetchContent_MakeAvailable(googlebenchmark)

  add_custom_target(benchmarks
    COMMENT "Building all ScanTailor benchmark executables"
  )

  set(SCANTAILOR_BENCHMARK_COMMANDS "")

  macro(add_benchmark_target _target _library)
    add_executable(${_target}
      ${CMAKE_SOURCE_DIR}/src/benchmarks/BenchmarkMain.cpp
      ${ARGN}
    )
    set_target_properties(${_target} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_compile_options(${_target} PRIVATE
      "$<$<CXX_COMPILER_ID:GNU,Clang>:-fsized-deallocation>"
    )
    add_dependencies(benchmarks ${_target})

    target_link_libraries(${_target}
      PRIVATE ${_library}
      PRIVATE benchmark::benchmark
    )
    target_include_directories(${_target}
      PRIVATE "${CMAKE_SOURCE_DIR}/src/benchmarks"
      PRIVATE $<TARGET_PROPERTY:${_library},INCLUDE_DIRECTORIES>
    )

    add_custom_target(run-${_target}
      COMMAND $<TARGET_FILE:${_target}> --benchmark_counters_tabular=true
      DEPENDS ${_target}
      WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
      USES_TERMINAL
      COMMENT "Running benchmark suite ${_target}"
    )
  endmacro()
endif()

