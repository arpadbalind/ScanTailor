// Copyright (C) 2019  Joseph Artsimovich <joseph.artsimovich@gmail.com>, 4lex4 <4lex49@zoho.com>
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include <QSize>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <gtest/gtest.h>
#include <random>

#include "GrayImage.h"
#include "Scale.h"

namespace {
using namespace imageproc;

constexpr int kSourceWidth{ 100 };
constexpr int kSourceHeight{ 100 };
constexpr unsigned int kSeedPart1{ 0x12345678U };
constexpr unsigned int kSeedPart2{ 0x9ABCDEF0U };
constexpr std::uint8_t kMaxPixelValue{ 255U };

constexpr int kHalfScaleDim{ 50 };
constexpr int kQuarterScaleWidth{ 25 };
constexpr int kDoubleScaleDim{ 200 };
constexpr int kTripleScaleHeight{ 300 };
constexpr int kFractionalDownDim{ 80 };
constexpr int kFractionalUpDim{ 140 };
constexpr int kMixedSmallDim{ 55 };
constexpr int kMixedLargeDim{ 145 };

// scaleToGray quantizes fractional source coordinates to a 1/32 subpixel grid:
// - box-area integration rounds boundaries to 1/32 px -> max diff <= 10, mean < 1.5 on white noise;
// - bilinear upscaling truncates X and Y to 1/32 px (up to ~2 * 255 / 32 ~= 16 in 2D white noise),
//   while on smooth gradients all modes match continuous double within <= 2 gray levels.
constexpr int kMaxBoxSubpixelDiff{ 10 };
constexpr double kMaxBoxMeanDiff{ 1.5 };
constexpr int kMaxBilinearSubpixelDiff{ 20 };
constexpr double kMaxBilinearMeanDiff{ 3.5 };
constexpr int kMaxSmoothGradientDiff{ 2 };
constexpr double kMaxSmoothGradientMeanDiff{ 0.5 };
constexpr double kRoundingHalfOffset{ 0.5 };

GrayImage referenceIntegerDownscale(const GrayImage& sourceImage, const QSize& destinationSize) {
  const int xScale{ sourceImage.width() / destinationSize.width() };
  const int yScale{ sourceImage.height() / destinationSize.height() };
  const auto blockArea{ static_cast<unsigned int>(xScale * yScale) };

  GrayImage referenceImage(destinationSize);
  const std::size_t sourceStride{ sourceImage.stride() };
  const std::size_t destinationStride{ referenceImage.stride() };

  for (int dstY{ 0 }; dstY < destinationSize.height(); ++dstY) {
    for (int dstX{ 0 }; dstX < destinationSize.width(); ++dstX) {
      unsigned int sum{ 0U };
      for (int offsetY{ 0 }; offsetY < yScale; ++offsetY) {
        const auto srcRowOffset{ static_cast<std::size_t>(dstY * yScale + offsetY) * sourceStride };
        for (int offsetX{ 0 }; offsetX < xScale; ++offsetX) {
          sum += sourceImage.data()[srcRowOffset + static_cast<std::size_t>(dstX * xScale + offsetX)];
        }
      }
      const unsigned int roundedAverage{ (sum + (blockArea / 2U)) / blockArea };
      referenceImage.data()[static_cast<std::size_t>(dstY) * destinationStride + static_cast<std::size_t>(dstX)]
          = static_cast<std::uint8_t>(roundedAverage);
    }
  }
  return referenceImage;
}

GrayImage referenceIntegerUpscale(const GrayImage& sourceImage, const QSize& destinationSize) {
  const int xScale{ destinationSize.width() / sourceImage.width() };
  const int yScale{ destinationSize.height() / sourceImage.height() };

  GrayImage referenceImage(destinationSize);
  const std::size_t sourceStride{ sourceImage.stride() };
  const std::size_t destinationStride{ referenceImage.stride() };

  for (int dstY{ 0 }; dstY < destinationSize.height(); ++dstY) {
    const auto srcRowOffset{ static_cast<std::size_t>(dstY / yScale) * sourceStride };
    const auto dstRowOffset{ static_cast<std::size_t>(dstY) * destinationStride };
    for (int dstX{ 0 }; dstX < destinationSize.width(); ++dstX) {
      referenceImage.data()[dstRowOffset + static_cast<std::size_t>(dstX)]
          = sourceImage.data()[srcRowOffset + static_cast<std::size_t>(dstX / xScale)];
    }
  }
  return referenceImage;
}

GrayImage referenceBoxAreaScale(const GrayImage& sourceImage, const QSize& destinationSize) {
  const int srcWidth{ sourceImage.width() };
  const int srcHeight{ sourceImage.height() };
  const int dstWidth{ destinationSize.width() };
  const int dstHeight{ destinationSize.height() };

  const double ratioX{ static_cast<double>(srcWidth) / static_cast<double>(dstWidth) };
  const double ratioY{ static_cast<double>(srcHeight) / static_cast<double>(dstHeight) };

  GrayImage referenceImage(destinationSize);
  const std::size_t sourceStride{ sourceImage.stride() };
  const std::size_t destinationStride{ referenceImage.stride() };

  for (int dstY{ 0 }; dstY < dstHeight; ++dstY) {
    const double srcTop{ static_cast<double>(dstY) * ratioY };
    const double srcBottom{ static_cast<double>(dstY + 1) * ratioY };
    const int firstSrcY{ static_cast<int>(std::floor(srcTop)) };
    const int lastSrcY{ std::min(srcHeight - 1, static_cast<int>(std::ceil(srcBottom)) - 1) };

    for (int dstX{ 0 }; dstX < dstWidth; ++dstX) {
      const double srcLeft{ static_cast<double>(dstX) * ratioX };
      const double srcRight{ static_cast<double>(dstX + 1) * ratioX };
      const int firstSrcX{ static_cast<int>(std::floor(srcLeft)) };
      const int lastSrcX{ std::min(srcWidth - 1, static_cast<int>(std::ceil(srcRight)) - 1) };

      double weightedSum{ 0.0 };
      double totalArea{ 0.0 };
      for (int srcY{ firstSrcY }; srcY <= lastSrcY; ++srcY) {
        const double weightY{ std::min(srcBottom, static_cast<double>(srcY + 1))
                              - std::max(srcTop, static_cast<double>(srcY)) };
        const auto srcRowOffset{ static_cast<std::size_t>(srcY) * sourceStride };
        for (int srcX{ firstSrcX }; srcX <= lastSrcX; ++srcX) {
          const double weightX{ std::min(srcRight, static_cast<double>(srcX + 1))
                                - std::max(srcLeft, static_cast<double>(srcX)) };
          const double weight{ weightX * weightY };
          weightedSum += static_cast<double>(sourceImage.data()[srcRowOffset + static_cast<std::size_t>(srcX)]) * weight;
          totalArea += weight;
        }
      }

      const int pixelValue{ static_cast<int>(std::floor((weightedSum / totalArea) + kRoundingHalfOffset)) };
      referenceImage.data()[static_cast<std::size_t>(dstY) * destinationStride + static_cast<std::size_t>(dstX)]
          = static_cast<std::uint8_t>(std::clamp(pixelValue, 0, static_cast<int>(kMaxPixelValue)));
    }
  }
  return referenceImage;
}

GrayImage referenceBilinearUpscale(const GrayImage& sourceImage, const QSize& destinationSize) {
  const int srcWidth{ sourceImage.width() };
  const int srcHeight{ sourceImage.height() };
  const int dstWidth{ destinationSize.width() };
  const int dstHeight{ destinationSize.height() };

  const double stepX{ static_cast<double>(srcWidth - 1) / static_cast<double>(dstWidth - 1) };
  const double stepY{ static_cast<double>(srcHeight - 1) / static_cast<double>(dstHeight - 1) };

  GrayImage referenceImage(destinationSize);
  const std::size_t sourceStride{ sourceImage.stride() };
  const std::size_t destinationStride{ referenceImage.stride() };

  for (int dstY{ 0 }; dstY < dstHeight; ++dstY) {
    const double coordY{ std::min(static_cast<double>(dstY) * stepY, static_cast<double>(srcHeight - 1)) };
    const int topY{ std::min(static_cast<int>(std::floor(coordY)), srcHeight - 2) };
    const double fracY{ coordY - static_cast<double>(topY) };
    const auto topRowOffset{ static_cast<std::size_t>(topY) * sourceStride };
    const auto bottomRowOffset{ static_cast<std::size_t>(topY + 1) * sourceStride };

    for (int dstX{ 0 }; dstX < dstWidth; ++dstX) {
      const double coordX{ std::min(static_cast<double>(dstX) * stepX, static_cast<double>(srcWidth - 1)) };
      const int leftX{ std::min(static_cast<int>(std::floor(coordX)), srcWidth - 2) };
      const double fracX{ coordX - static_cast<double>(leftX) };

      const double topLeft{ static_cast<double>(sourceImage.data()[topRowOffset + static_cast<std::size_t>(leftX)]) };
      const double topRight{
        static_cast<double>(sourceImage.data()[topRowOffset + static_cast<std::size_t>(leftX + 1)])
      };
      const double bottomLeft{
        static_cast<double>(sourceImage.data()[bottomRowOffset + static_cast<std::size_t>(leftX)])
      };
      const double bottomRight{
        static_cast<double>(sourceImage.data()[bottomRowOffset + static_cast<std::size_t>(leftX + 1)])
      };

      const double interpolated{ topLeft * (1.0 - fracX) * (1.0 - fracY) + topRight * fracX * (1.0 - fracY)
                                 + bottomLeft * (1.0 - fracX) * fracY + bottomRight * fracX * fracY };
      const int pixelValue{ static_cast<int>(std::floor(interpolated + kRoundingHalfOffset)) };
      referenceImage.data()[static_cast<std::size_t>(dstY) * destinationStride + static_cast<std::size_t>(dstX)]
          = static_cast<std::uint8_t>(std::clamp(pixelValue, 0, static_cast<int>(kMaxPixelValue)));
    }
  }
  return referenceImage;
}

void expectCloseImages(const GrayImage& actualImage,
                       const GrayImage& expectedImage,
                       const int maxAllowedDiff,
                       const double maxMeanDiff) {
  ASSERT_EQ(actualImage.size(), expectedImage.size());

  const int width{ actualImage.width() };
  const int height{ actualImage.height() };
  const std::size_t actualStride{ actualImage.stride() };
  const std::size_t expectedStride{ expectedImage.stride() };

  int maxObservedDiff{ 0 };
  long long totalAbsDiff{ 0 };

  for (int posY{ 0 }; posY < height; ++posY) {
    const auto actualRow{ static_cast<std::size_t>(posY) * actualStride };
    const auto expectedRow{ static_cast<std::size_t>(posY) * expectedStride };
    for (int posX{ 0 }; posX < width; ++posX) {
      const int actualVal{ actualImage.data()[actualRow + static_cast<std::size_t>(posX)] };
      const int expectedVal{ expectedImage.data()[expectedRow + static_cast<std::size_t>(posX)] };
      const int diff{ std::abs(actualVal - expectedVal) };
      maxObservedDiff = std::max(maxObservedDiff, diff);
      totalAbsDiff += diff;
    }
  }

  const double meanAbsDiff{ static_cast<double>(totalAbsDiff) / static_cast<double>(width * height) };
  EXPECT_LE(maxObservedDiff, maxAllowedDiff);
  EXPECT_LE(meanAbsDiff, maxMeanDiff);
}
}  // namespace

namespace imageproc::tests {

TEST(ScaleTestSuite, test_null_image) {
  const GrayImage nullImage;
  EXPECT_TRUE(scaleToGray(nullImage, QSize(1, 1)).isNull());
}

TEST(ScaleTestSuite, test_random_image) {
  GrayImage sourceImage(QSize(kSourceWidth, kSourceHeight));

  std::seed_seq seedSequence{ kSeedPart1, kSeedPart2 };
  std::mt19937_64 generator{ seedSequence };
  std::uniform_int_distribution<int> distribution{ 0, static_cast<int>(kMaxPixelValue) };

  const std::size_t stride{ sourceImage.stride() };
  for (int posY{ 0 }; posY < sourceImage.height(); ++posY) {
    const auto rowOffset{ static_cast<std::size_t>(posY) * stride };
    for (int posX{ 0 }; posX < sourceImage.width(); ++posX) {
      sourceImage.data()[rowOffset + static_cast<std::size_t>(posX)]
          = static_cast<std::uint8_t>(distribution(generator));
    }
  }

  // Exact integer downscaling (both square and non-square factors).
  const QSize halfSize{ kHalfScaleDim, kHalfScaleDim };
  EXPECT_EQ(scaleToGray(sourceImage, halfSize), referenceIntegerDownscale(sourceImage, halfSize));

  const QSize nonSquareDownSize{ kQuarterScaleWidth, kHalfScaleDim };
  EXPECT_EQ(scaleToGray(sourceImage, nonSquareDownSize), referenceIntegerDownscale(sourceImage, nonSquareDownSize));

  // Exact integer upscaling (both square and non-square factors).
  const QSize doubleSize{ kDoubleScaleDim, kDoubleScaleDim };
  EXPECT_EQ(scaleToGray(sourceImage, doubleSize), referenceIntegerUpscale(sourceImage, doubleSize));

  const QSize nonSquareUpSize{ kDoubleScaleDim, kTripleScaleHeight };
  EXPECT_EQ(scaleToGray(sourceImage, nonSquareUpSize), referenceIntegerUpscale(sourceImage, nonSquareUpSize));

  // Fractional downscaling and mixed scaling (32x32 subpixel box area integration).
  for (const QSize targetSize : { QSize{ kFractionalDownDim, kFractionalDownDim },
                                  QSize{ kMixedSmallDim, kMixedLargeDim },
                                  QSize{ kMixedLargeDim, kMixedSmallDim } }) {
    expectCloseImages(scaleToGray(sourceImage, targetSize), referenceBoxAreaScale(sourceImage, targetSize),
                      kMaxBoxSubpixelDiff, kMaxBoxMeanDiff);
  }

  // Fractional upscaling (32x32 subpixel bilinear interpolation).
  const QSize fractionalUpSize{ kFractionalUpDim, kFractionalUpDim };
  expectCloseImages(scaleToGray(sourceImage, fractionalUpSize), referenceBilinearUpscale(sourceImage, fractionalUpSize),
                    kMaxBilinearSubpixelDiff, kMaxBilinearMeanDiff);
}

TEST(ScaleTestSuite, test_smooth_gradient_image) {
  GrayImage gradientImage(QSize(kSourceWidth, kSourceHeight));
  const std::size_t stride{ gradientImage.stride() };

  for (int posY{ 0 }; posY < gradientImage.height(); ++posY) {
    const auto rowOffset{ static_cast<std::size_t>(posY) * stride };
    for (int posX{ 0 }; posX < gradientImage.width(); ++posX) {
      const int value{ ((posX + posY) * static_cast<int>(kMaxPixelValue))
                       / ((gradientImage.width() - 1) + (gradientImage.height() - 1)) };
      gradientImage.data()[rowOffset + static_cast<std::size_t>(posX)] = static_cast<std::uint8_t>(value);
    }
  }

  const QSize fractionalDownSize{ kFractionalDownDim, kFractionalDownDim };
  expectCloseImages(scaleToGray(gradientImage, fractionalDownSize),
                    referenceBoxAreaScale(gradientImage, fractionalDownSize), kMaxSmoothGradientDiff,
                    kMaxSmoothGradientMeanDiff);

  const QSize fractionalUpSize{ kFractionalUpDim, kFractionalUpDim };
  expectCloseImages(scaleToGray(gradientImage, fractionalUpSize),
                    referenceBilinearUpscale(gradientImage, fractionalUpSize), kMaxSmoothGradientDiff,
                    kMaxSmoothGradientMeanDiff);
}

}  // namespace imageproc::tests
