// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#pragma once

#include <benchmark/benchmark.h>
#include <cstdint>

namespace benchmarks {

struct AllocationSnapshot {
  std::uint64_t allocations{0};
  std::uint64_t deallocations{0};
  std::uint64_t allocatedBytes{0};
};

[[nodiscard]] AllocationSnapshot currentThreadAllocationSnapshot() noexcept;

/**
 * \brief RAII helper that records per-iteration heap allocation count and byte churn
 *        into Google Benchmark's tabular user counters ("allocs/op", "alloc_bytes/op").
 */
class ScopedAllocationCounter {
 public:
  explicit ScopedAllocationCounter(benchmark::State& state) noexcept
      : m_state(&state), m_startSnapshot(currentThreadAllocationSnapshot()) {}

  ~ScopedAllocationCounter() {
    const AllocationSnapshot endSnapshot{currentThreadAllocationSnapshot()};
    const auto totalAllocations{static_cast<double>(endSnapshot.allocations - m_startSnapshot.allocations)};
    const auto totalBytes{static_cast<double>(endSnapshot.allocatedBytes - m_startSnapshot.allocatedBytes)};

    m_state->counters["allocs/op"] = benchmark::Counter(totalAllocations, benchmark::Counter::kAvgIterations);
    m_state->counters["alloc_bytes/op"]
        = benchmark::Counter(totalBytes, benchmark::Counter::kAvgIterations, benchmark::Counter::OneK::kIs1024);
  }

  ScopedAllocationCounter(const ScopedAllocationCounter&) = delete;
  ScopedAllocationCounter& operator=(const ScopedAllocationCounter&) = delete;
  ScopedAllocationCounter(ScopedAllocationCounter&&) = delete;
  ScopedAllocationCounter& operator=(ScopedAllocationCounter&&) = delete;

 private:
  benchmark::State* m_state;
  AllocationSnapshot m_startSnapshot;
};

}  // namespace benchmarks
