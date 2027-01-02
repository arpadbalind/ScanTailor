// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include <benchmark/benchmark.h>
#include <QApplication>
#include <QRect>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOptionDockWidget>
#include <array>
#include <memory>
#include <random>

#include "AllocationCounter.h"
#include "BWColor.h"
#include "BinaryImage.h"
#include "Despeckle.h"
#include "Dpi.h"
#include "IconCachingProxyStyle.h"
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

constexpr int kDockHeaderWidth{260};
constexpr int kDockHeaderHeight{28};

void ensureOffscreenQApplication() {
  if (QApplication::instance() != nullptr) {
    return;
  }
  static int argc{3};
  static auto arg0{std::to_array("core-benchmarks")};
  static auto arg1{std::to_array("-platform")};
  static auto arg2{std::to_array("offscreen")};
  static std::array<char*, 4> argv{arg0.data(), arg1.data(), arg2.data(), nullptr};
  static const auto app{std::make_unique<QApplication>(argc, argv.data())};
}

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

void benchDockSubElementRectUncachedFusion(benchmark::State& state) {
  ensureOffscreenQApplication();
  const std::unique_ptr<QStyle> fusionStyle{QStyleFactory::create("Fusion")};

  QStyleOptionDockWidget dockOption;
  dockOption.rect = QRect(0, 0, kDockHeaderWidth, kDockHeaderHeight);
  dockOption.closable = true;
  dockOption.floatable = true;
  dockOption.movable = true;

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    QRect closeRect{fusionStyle->subElementRect(QStyle::SE_DockWidgetCloseButton, &dockOption, nullptr)};
    QRect floatRect{fusionStyle->subElementRect(QStyle::SE_DockWidgetFloatButton, &dockOption, nullptr)};
    benchmark::DoNotOptimize(closeRect);
    benchmark::DoNotOptimize(floatRect);
  }
}

void benchDockSubElementRectCachedProxy(benchmark::State& state) {
  ensureOffscreenQApplication();
  const IconCachingProxyStyle cachingStyle(QStyleFactory::create("Fusion"));

  QStyleOptionDockWidget dockOption;
  dockOption.rect = QRect(0, 0, kDockHeaderWidth, kDockHeaderHeight);
  dockOption.closable = true;
  dockOption.floatable = true;
  dockOption.movable = true;

  // Warm the cache once (simulating initial dock paint at startup).
  (void) cachingStyle.subElementRect(QStyle::SE_DockWidgetCloseButton, &dockOption, nullptr);
  (void) cachingStyle.subElementRect(QStyle::SE_DockWidgetFloatButton, &dockOption, nullptr);

  const benchmarks::ScopedAllocationCounter allocationCounter(state);
  for ([[maybe_unused]] const auto _ : state) {
    QRect closeRect{cachingStyle.subElementRect(QStyle::SE_DockWidgetCloseButton, &dockOption, nullptr)};
    QRect floatRect{cachingStyle.subElementRect(QStyle::SE_DockWidgetFloatButton, &dockOption, nullptr)};
    benchmark::DoNotOptimize(closeRect);
    benchmark::DoNotOptimize(floatRect);
  }
}

BENCHMARK(benchDockSubElementRectUncachedFusion)->Unit(benchmark::kNanosecond);
BENCHMARK(benchDockSubElementRectCachedProxy)->Unit(benchmark::kNanosecond);

}  // namespace
