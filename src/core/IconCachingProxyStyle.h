// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#pragma once

#include <QIcon>
#include <QPalette>
#include <QProxyStyle>
#include <QStyle>
#include <array>
#include <cstddef>

class QStyleOption;
class QWidget;

/**
 * \brief QProxyStyle wrapper that caches QStyle::standardIcon() results.
 *
 * Qt 6's QFusionStyle::standardIcon() reconstructs uncached QIcon objects and probes
 * QResource/QImageReader on every call (triggered repeatedly by QDockWidget::paintEvent
 * via QCommonStyle::subElementRect), causing millions of short-lived QString allocations.
 */
class IconCachingProxyStyle : public QProxyStyle {
  Q_OBJECT
 public:
  explicit IconCachingProxyStyle(QStyle* baseStyle = nullptr);

  ~IconCachingProxyStyle() override = default;

  IconCachingProxyStyle(const IconCachingProxyStyle&) = delete;
  IconCachingProxyStyle& operator=(const IconCachingProxyStyle&) = delete;
  IconCachingProxyStyle(IconCachingProxyStyle&&) = delete;
  IconCachingProxyStyle& operator=(IconCachingProxyStyle&&) = delete;

  [[nodiscard]] QIcon standardIcon(StandardPixmap standardIcon,
                                   const QStyleOption* option = nullptr,
                                   const QWidget* widget = nullptr) const override;

  void polish(QPalette& palette) override;

  void clearIconCache() noexcept;

 private:
  static constexpr std::size_t kCachedStandardPixmapCount{128};
  static constexpr std::size_t kDirectionCount{2};

  struct CachedIconEntry {
    QIcon icon;
    bool initialized{false};
  };

  using DirectionIconCache = std::array<CachedIconEntry, kCachedStandardPixmapCount>;
  mutable std::array<DirectionIconCache, kDirectionCount> m_iconCache{};
};

