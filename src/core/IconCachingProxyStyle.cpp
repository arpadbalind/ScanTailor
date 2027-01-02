// Copyright (C) 2027  ScanTailor Advanced contributors
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include "IconCachingProxyStyle.h"

#include <QGuiApplication>
#include <QIcon>
#include <QPalette>
#include <QProxyStyle>
#include <QStyle>
#include <QStyleOption>
#include <QWidget>
#include <Qt>
#include <cstddef>
#include <utility>

namespace {

[[nodiscard]] std::size_t resolveDirectionIndex(const QStyleOption* option, const QWidget* widget) {
  if (option != nullptr) {
    return (option->direction == Qt::RightToLeft) ? 1U : 0U;
  }
  if (widget != nullptr) {
    return (widget->layoutDirection() == Qt::RightToLeft) ? 1U : 0U;
  }
  return QGuiApplication::isRightToLeft() ? 1U : 0U;
}

}  // namespace

IconCachingProxyStyle::IconCachingProxyStyle(QStyle* baseStyle) : QProxyStyle(baseStyle) {}

QIcon IconCachingProxyStyle::standardIcon(const StandardPixmap standardIcon,
                                          const QStyleOption* option,
                                          const QWidget* widget) const {
  const auto iconIndex{static_cast<int>(standardIcon)};
  if ((iconIndex >= 0) && std::cmp_less(iconIndex, kCachedStandardPixmapCount)) {
    const std::size_t directionIndex{resolveDirectionIndex(option, widget)};
    CachedIconEntry& entry{m_iconCache[directionIndex][static_cast<std::size_t>(iconIndex)]};
    if (!entry.initialized) {
      entry.icon = QProxyStyle::standardIcon(standardIcon, option, widget);
      entry.initialized = true;
    }
    return entry.icon;
  }

  return QProxyStyle::standardIcon(standardIcon, option, widget);
}

void IconCachingProxyStyle::polish(QPalette& palette) {
  QProxyStyle::polish(palette);
  clearIconCache();
}

void IconCachingProxyStyle::clearIconCache() noexcept {
  for (DirectionIconCache& directionCache : m_iconCache) {
    for (CachedIconEntry& entry : directionCache) {
      entry.icon = QIcon();
      entry.initialized = false;
    }
  }
}
