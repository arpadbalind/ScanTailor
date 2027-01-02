// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include "AllocationCounter.h"

#include <benchmark/benchmark.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>

namespace {

benchmarks::AllocationSnapshot& threadAllocations() noexcept {
  thread_local benchmarks::AllocationSnapshot stats{};
  return stats;
}

void* allocateRaw(const std::size_t size) noexcept {
  const std::size_t effectiveSize{std::max<std::size_t>(size, 1U)};
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,hicpp-no-malloc,cppcoreguidelines-owning-memory)
  void* pointer{std::malloc(effectiveSize)};
  if (pointer != nullptr) {
    auto& stats{threadAllocations()};
    ++stats.allocations;
    stats.allocatedBytes += size;
  }
  return pointer;
}

void* allocateAlignedRaw(const std::size_t size, const std::align_val_t alignment) noexcept {
  const std::size_t effectiveAlignment{std::max(std::to_underlying(alignment), sizeof(void*))};
  const std::size_t minSize{std::max<std::size_t>(size, 1U)};
  const std::size_t alignedSize{((minSize + effectiveAlignment - 1U) / effectiveAlignment) * effectiveAlignment};
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,hicpp-no-malloc,cppcoreguidelines-owning-memory)
  void* pointer{std::aligned_alloc(effectiveAlignment, alignedSize)};
  if (pointer != nullptr) {
    auto& stats{threadAllocations()};
    ++stats.allocations;
    stats.allocatedBytes += size;
  }
  return pointer;
}

void deallocateRaw(void* pointer) noexcept {
  if (pointer != nullptr) {
    ++threadAllocations().deallocations;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,hicpp-no-malloc,cppcoreguidelines-owning-memory)
    std::free(pointer);
  }
}

class ThreadAllocationMemoryManager : public benchmark::MemoryManager {
 public:
  void Start() noexcept override { m_startSnapshot = benchmarks::currentThreadAllocationSnapshot(); }

  void Stop(Result& result) noexcept override {
    const benchmarks::AllocationSnapshot endSnapshot{benchmarks::currentThreadAllocationSnapshot()};
    result.num_allocs = static_cast<std::int64_t>(endSnapshot.allocations - m_startSnapshot.allocations);
    result.total_allocated_bytes
        = static_cast<std::int64_t>(endSnapshot.allocatedBytes - m_startSnapshot.allocatedBytes);
  }

 private:
  benchmarks::AllocationSnapshot m_startSnapshot{};
};

}  // namespace

namespace benchmarks {

AllocationSnapshot currentThreadAllocationSnapshot() noexcept {
  return threadAllocations();
}

}  // namespace benchmarks

void* operator new(std::size_t size) {
  if (void* pointer{allocateRaw(size)}; pointer != nullptr) {
    return pointer;
  }
  throw std::bad_alloc();
}

void* operator new[](std::size_t size) {
  if (void* pointer{allocateRaw(size)}; pointer != nullptr) {
    return pointer;
  }
  throw std::bad_alloc();
}

void* operator new(std::size_t size, const std::nothrow_t& /*tag*/) noexcept {
  return allocateRaw(size);
}

void* operator new[](std::size_t size, const std::nothrow_t& /*tag*/) noexcept {
  return allocateRaw(size);
}

void* operator new(std::size_t size, std::align_val_t alignment) {
  if (void* pointer{allocateAlignedRaw(size, alignment)}; pointer != nullptr) {
    return pointer;
  }
  throw std::bad_alloc();
}

void* operator new[](std::size_t size, std::align_val_t alignment) {
  if (void* pointer{allocateAlignedRaw(size, alignment)}; pointer != nullptr) {
    return pointer;
  }
  throw std::bad_alloc();
}

void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t& /*tag*/) noexcept {
  return allocateAlignedRaw(size, alignment);
}

void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t& /*tag*/) noexcept {
  return allocateAlignedRaw(size, alignment);
}

void operator delete(void* pointer) noexcept {
  deallocateRaw(pointer);
}

void operator delete[](void* pointer) noexcept {
  deallocateRaw(pointer);
}

void operator delete(void* pointer, const std::nothrow_t& /*tag*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete[](void* pointer, const std::nothrow_t& /*tag*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete(void* pointer, std::align_val_t /*alignment*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete[](void* pointer, std::align_val_t /*alignment*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete(void* pointer, std::align_val_t /*alignment*/, const std::nothrow_t& /*tag*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete[](void* pointer, std::align_val_t /*alignment*/, const std::nothrow_t& /*tag*/) noexcept {
  deallocateRaw(pointer);
}

#if defined(__cpp_sized_deallocation)
void operator delete(void* pointer, std::size_t /*size*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete[](void* pointer, std::size_t /*size*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete(void* pointer, std::size_t /*size*/, std::align_val_t /*alignment*/) noexcept {
  deallocateRaw(pointer);
}

void operator delete[](void* pointer, std::size_t /*size*/, std::align_val_t /*alignment*/) noexcept {
  deallocateRaw(pointer);
}
#endif

int main(int argc, char** argv) {
  const auto memoryManager{std::make_unique<ThreadAllocationMemoryManager>()};
  benchmark::RegisterMemoryManager(memoryManager.get());
  benchmark::Initialize(&argc, argv);
  if (benchmark::ReportUnrecognizedArguments(argc, argv)) {
    return 1;
  }
  benchmark::RunSpecifiedBenchmarks();
  benchmark::Shutdown();
  benchmark::RegisterMemoryManager(nullptr);
  return 0;
}
