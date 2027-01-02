// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include <benchmark/benchmark.h>
#include <QRect>
#include <random>

#include "AllocationCounter.h"
#include "BWColor.h"
#include "BinaryImage.h"
#include "Despeckle.h"
#include "Dpi.h"
#include "NullTaskStatus.h"

namespace {

constexpr int kPageWidth{2000};
constexpr int kPageHeight{2800};
constexpr int kScanDpi{300};

constexpr int kMarginSize{160};
constexpr int kLineHeight{26};
constexpr int kLineSpacing{48};
constexpr int kGlyphWidth{18};
constexpr int kGlyphSpacing{24};
constexpr int kSpeckleCount{3500};
constexpr int kMaxSpeckleSize{3};

constexpr unsigned int kSeedPart1{0xCAFEBABEU};
constexpr unsigned int kSeedPart2{0x8BADF00DU};

imageproc::BinaryImage buildSyntheticSpeckledPage() {
  imageproc::BinaryImage page(kPageWidth, kPageHeight, imageproc::BWColor::WHITE);

  // Add simulated text glyphs so Voronoi segmentation has realistic big/medium components.
  for (int posY{kMarginSize}; posY + kLineHeight < kPageHeight - kMarginSize; posY += kLineSpacing) {
    for (int posX{kMarginSize}; posX + kGlyphWidth < kPageWidth - kMarginSize; posX += kGlyphSpacing) {
      page.fill(QRect(posX, posY, kGlyphWidth, kLineHeight), imageproc::BWColor::BLACK);
    }
  }

  // Scatter small random speckles across the page to exercise voronoiDistances() adjacency map.
  std::seed_seq seedSequence{kSeedPart1, kSeedPart2};
  std::mt19937 generator{seedSequence};
  std::uniform_int_distribution<int> distX{0, kPageWidth - kMaxSpeckleSize - 1};
  std::uniform_int_distribution<int> distY{0, kPageHeight - kMaxSpeckleSize - 1};
  std::uniform_int_distribution<int> distSize{1, kMaxSpeckleSize};

  for (int idx{0}; idx < kSpeckleCount; ++idx) {
    const int posX{distX(generator)};
    const int posY{distY(generator)};
    const int width{distSize(generator)};
    const int height{distSize(generator)};
    page.fill(QRect(posX, posY, width, height), imageproc::BWColor::BLACK);
  }

  return page;
}

void benchDespeckleNormal(benchmark::State& state) {
  const imageproc::BinaryImage sourcePage{buildSyntheticSpeckledPage()};
  const Dpi scanDpi{kScanDpi, kScanDpi};
  const NullTaskStatus status;

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    imageproc::BinaryImage despeckled{Despeckle::despeckle(sourcePage, scanDpi, Despeckle::Level::NORMAL, status)};
    benchmark::DoNotOptimize(despeckled);
  }
}

BENCHMARK(benchDespeckleNormal)->Unit(benchmark::kMillisecond);

}  // namespace
