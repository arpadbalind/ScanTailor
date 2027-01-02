// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include <gtest/gtest.h>
#include <QApplication>
#include <QIcon>
#include <QPalette>
#include <QRect>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOptionDockWidget>
#include <Qt>
#include <array>
#include <memory>

#include "IconCachingProxyStyle.h"

namespace {

constexpr int kDockOptionWidth{240};
constexpr int kDockOptionHeight{28};

void ensureOffscreenQApplication() {
  if (QApplication::instance() != nullptr) {
    return;
  }
  static int argc{3};
  static std::array<char, 11> arg0{"core-tests"};
  static std::array<char, 10> arg1{"-platform"};
  static std::array<char, 10> arg2{"offscreen"};
  static std::array<char*, 4> argv{arg0.data(), arg1.data(), arg2.data(), nullptr};
  static const auto app{std::make_unique<QApplication>(argc, argv.data())};
}

}  // namespace

namespace Tests {

TEST(IconCachingProxyStyleTestSuite, caches_dock_and_titlebar_standard_icons) {
  ensureOffscreenQApplication();

  QStyle* fusionBase{QStyleFactory::create("Fusion")};
  ASSERT_NE(fusionBase, nullptr);
  const IconCachingProxyStyle cachingStyle(fusionBase);

  const QIcon closeIconFirst{cachingStyle.standardIcon(QStyle::SP_TitleBarCloseButton)};
  const QIcon closeIconSecond{cachingStyle.standardIcon(QStyle::SP_TitleBarCloseButton)};
  EXPECT_FALSE(closeIconFirst.isNull());
  EXPECT_EQ(closeIconFirst.cacheKey(), closeIconSecond.cacheKey());

  const QIcon normalIconFirst{cachingStyle.standardIcon(QStyle::SP_TitleBarNormalButton)};
  const QIcon normalIconSecond{cachingStyle.standardIcon(QStyle::SP_TitleBarNormalButton)};
  EXPECT_FALSE(normalIconFirst.isNull());
  EXPECT_EQ(normalIconFirst.cacheKey(), normalIconSecond.cacheKey());
}

TEST(IconCachingProxyStyleTestSuite, preserves_layout_direction_specific_icons) {
  ensureOffscreenQApplication();

  const IconCachingProxyStyle cachingStyle(QStyleFactory::create("Fusion"));

  QStyleOption ltrOption;
  ltrOption.direction = Qt::LeftToRight;

  QStyleOption rtlOption;
  rtlOption.direction = Qt::RightToLeft;

  const QIcon ltrBackFirst{cachingStyle.standardIcon(QStyle::SP_ArrowBack, &ltrOption)};
  const QIcon rtlBackFirst{cachingStyle.standardIcon(QStyle::SP_ArrowBack, &rtlOption)};
  const QIcon ltrBackSecond{cachingStyle.standardIcon(QStyle::SP_ArrowBack, &ltrOption)};
  const QIcon rtlBackSecond{cachingStyle.standardIcon(QStyle::SP_ArrowBack, &rtlOption)};

  EXPECT_EQ(ltrBackFirst.cacheKey(), ltrBackSecond.cacheKey());
  EXPECT_EQ(rtlBackFirst.cacheKey(), rtlBackSecond.cacheKey());
  EXPECT_NE(ltrBackFirst.cacheKey(), rtlBackFirst.cacheKey());
}

TEST(IconCachingProxyStyleTestSuite, dock_sub_element_rect_uses_cached_proxy_icons) {
  ensureOffscreenQApplication();

  std::unique_ptr<QStyle> rawFusion{QStyleFactory::create("Fusion")};
  ASSERT_NE(rawFusion, nullptr);
  const IconCachingProxyStyle cachingStyle(QStyleFactory::create("Fusion"));

  QStyleOptionDockWidget dockOption;
  dockOption.rect = QRect(0, 0, kDockOptionWidth, kDockOptionHeight);
  dockOption.closable = true;
  dockOption.floatable = true;
  dockOption.movable = true;

  const QRect expectedCloseRect{rawFusion->subElementRect(QStyle::SE_DockWidgetCloseButton, &dockOption, nullptr)};
  const QRect actualCloseRect{cachingStyle.subElementRect(QStyle::SE_DockWidgetCloseButton, &dockOption, nullptr)};
  EXPECT_EQ(actualCloseRect, expectedCloseRect);

  const QRect expectedFloatRect{rawFusion->subElementRect(QStyle::SE_DockWidgetFloatButton, &dockOption, nullptr)};
  const QRect actualFloatRect{cachingStyle.subElementRect(QStyle::SE_DockWidgetFloatButton, &dockOption, nullptr)};
  EXPECT_EQ(actualFloatRect, expectedFloatRect);
}

TEST(IconCachingProxyStyleTestSuite, polish_palette_clears_cached_icons) {
  ensureOffscreenQApplication();

  IconCachingProxyStyle cachingStyle(QStyleFactory::create("Fusion"));
  const QIcon beforePolish{cachingStyle.standardIcon(QStyle::SP_TitleBarCloseButton)};
  ASSERT_FALSE(beforePolish.isNull());

  QPalette palette{QApplication::palette()};
  cachingStyle.polish(palette);

  const QIcon afterPolish{cachingStyle.standardIcon(QStyle::SP_TitleBarCloseButton)};
  EXPECT_FALSE(afterPolish.isNull());
  EXPECT_NE(beforePolish.cacheKey(), afterPolish.cacheKey());
}

}  // namespace Tests
