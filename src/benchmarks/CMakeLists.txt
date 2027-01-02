add_benchmark_target(imageproc-benchmarks imageproc
  BenchImageproc.cpp
)

add_benchmark_target(core-benchmarks core
  BenchCore.cpp
)

add_custom_target(run-benchmarks
  DEPENDS run-imageproc-benchmarks run-core-benchmarks
  COMMENT "Running all ScanTailor benchmark suites"
)

