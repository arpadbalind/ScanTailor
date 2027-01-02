// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include <benchmark/benchmark.h>
#include <QRect>
#include <QSize>
#include <cstddef>
#include <cstdint>
#include <random>

#include "AllocationCounter.h"
#include "BWColor.h"
#include "BinaryImage.h"
#include "GrayImage.h"
#include "MaxWhitespaceFinder.h"
#include "Scale.h"

namespace {
using namespace imageproc;

constexpr int kPageWidth{2400};
constexpr int kPageHeight{3400};
constexpr int kHalfPageWidth{1200};
constexpr int kHalfPageHeight{1700};
constexpr int kFractionalDownWidth{1600};
constexpr int kFractionalDownHeight{2266};
constexpr int kFractionalUpWidth{1680};
constexpr int kFractionalUpHeight{2380};

constexpr int kMarginSize{180};
constexpr int kColumnGap{80};
constexpr int kLineHeight{28};
constexpr int kLineSpacing{46};
constexpr int kWordWidth{110};
constexpr int kWordSpacing{135};
constexpr int kMinWhitespaceWidth{40};
constexpr int kMinWhitespaceHeight{40};
constexpr int kMaxWhitespaceRegionsToExtract{40};

constexpr unsigned int kSeedPart1{0x2468ACE0U};
constexpr unsigned int kSeedPart2{0x13579BDFU};
constexpr int kMaxGrayValue{255};

BinaryImage buildSyntheticTwoColumnPage() {
  BinaryImage page(kPageWidth, kPageHeight, BWColor::WHITE);

  const int columnWidth{(kPageWidth - (2 * kMarginSize) - kColumnGap) / 2};
  const int leftColumnX{kMarginSize};
  const int rightColumnX{kMarginSize + columnWidth + kColumnGap};

  for (int posY{kMarginSize}; posY + kLineHeight < kPageHeight - kMarginSize; posY += kLineSpacing) {
    for (int offset{0}; offset + kWordWidth < columnWidth; offset += kWordSpacing) {
      page.fill(QRect(leftColumnX + offset, posY, kWordWidth, kLineHeight), BWColor::BLACK);
      page.fill(QRect(rightColumnX + offset, posY, kWordWidth, kLineHeight), BWColor::BLACK);
    }
  }
  return page;
}

GrayImage buildSyntheticGrayPage(const int width, const int height) {
  GrayImage page(QSize(width, height));
  std::seed_seq seedSequence{kSeedPart1, kSeedPart2};
  std::mt19937 generator{seedSequence};
  std::uniform_int_distribution<int> distribution{0, kMaxGrayValue};

  const std::size_t stride{page.stride()};
  for (int posY{0}; posY < height; ++posY) {
    const auto rowOffset{static_cast<std::size_t>(posY) * stride};
    for (int posX{0}; posX < width; ++posX) {
      page.data()[rowOffset + static_cast<std::size_t>(posX)] = static_cast<std::uint8_t>(distribution(generator));
    }
  }
  return page;
}

void benchMaxWhitespaceFinder(benchmark::State& state) {
  const BinaryImage page{buildSyntheticTwoColumnPage()};
  const QSize minSize{kMinWhitespaceWidth, kMinWhitespaceHeight};

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    MaxWhitespaceFinder finder(page, minSize);
    for (int regionIdx{0}; regionIdx < kMaxWhitespaceRegionsToExtract; ++regionIdx) {
      QRect region{finder.next()};
      benchmark::DoNotOptimize(region);
      if (region.isNull()) {
        break;
      }
    }
  }
}

void benchScaleDownInteger(benchmark::State& state) {
  const GrayImage sourcePage{buildSyntheticGrayPage(kPageWidth, kPageHeight)};
  const QSize targetSize{kHalfPageWidth, kHalfPageHeight};

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    GrayImage scaled{scaleToGray(sourcePage, targetSize)};
    benchmark::DoNotOptimize(scaled);
  }
}

void benchScaleDownFractional(benchmark::State& state) {
  const GrayImage sourcePage{buildSyntheticGrayPage(kPageWidth, kPageHeight)};
  const QSize targetSize{kFractionalDownWidth, kFractionalDownHeight};

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    GrayImage scaled{scaleToGray(sourcePage, targetSize)};
    benchmark::DoNotOptimize(scaled);
  }
}

void benchScaleUpFractional(benchmark::State& state) {
  const GrayImage sourcePage{buildSyntheticGrayPage(kHalfPageWidth, kHalfPageHeight)};
  const QSize targetSize{kFractionalUpWidth, kFractionalUpHeight};

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    GrayImage scaled{scaleToGray(sourcePage, targetSize)};
    benchmark::DoNotOptimize(scaled);
  }
}

BENCHMARK(benchMaxWhitespaceFinder)->Unit(benchmark::kMillisecond);
BENCHMARK(benchScaleDownInteger)->Unit(benchmark::kMillisecond);
BENCHMARK(benchScaleDownFractional)->Unit(benchmark::kMillisecond);
BENCHMARK(benchScaleUpFractional)->Unit(benchmark::kMillisecond);

}  // namespace
