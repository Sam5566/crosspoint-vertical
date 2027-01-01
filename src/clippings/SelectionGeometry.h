#pragma once

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <utility>

#include "components/themes/BaseTheme.h"

namespace selectionGeometry {
// Consume press edges only: display refresh can outlast the input's held-state snapshot.
inline int horizontalIndex(const int selected, const int count, const bool leftPressed, const bool rightPressed,
                           const bool readingOrderRtl = false) {
  if (count <= 0) return -1;
  const int direction = static_cast<int>(rightPressed) - static_cast<int>(leftPressed);
  return std::clamp(selected + (readingOrderRtl ? -direction : direction), 0, count - 1);
}

inline int keepVisible(const int position, const int extent, const int start, const int size) {
  return position < start ? start - position : std::min(0, start + size - position - extent);
}

inline bool atBottomEdge(const Rect safe, const int lineHeight, const int x, const int y) {
  return x >= safe.x && x < safe.x + safe.width && y >= safe.y + safe.height - lineHeight;
}

inline bool nearerWord(const Rect candidate, const Rect current, const int x, const int y) {
  const auto distance = [x, y](const Rect word) {
    return std::pair{std::abs(word.y + word.height / 2 - y), std::max({word.x - x, 0, x - (word.x + word.width)})};
  };
  return distance(candidate) < distance(current);
}

// Vertical text: the nearest column first, then the nearest word in it.
inline bool nearerWordInColumns(const Rect candidate, const Rect current, const int x, const int y) {
  const auto turned = [](const Rect rect) { return Rect{rect.y, rect.x, rect.height, rect.width}; };
  return nearerWord(turned(candidate), turned(current), y, x);
}

inline Rect actions(const Rect safe, const int textTop, const int height, const int gap, const int preferredWidth = 0,
                    const int anchorX = 0, const int textBottom = 0, const int wordHeight = 0, const int handleSize = 0,
                    const int firstWordY = -1) {
  const int width = preferredWidth > 0 ? std::min(safe.width, preferredWidth) : safe.width;
  int popupY = textTop - height - gap;
  if (popupY < safe.y) {
    if (textBottom > 0) {
      const int startY = firstWordY >= 0 ? firstWordY : textTop;
      popupY = startY + wordHeight + handleSize + gap;
      const int below = textBottom + handleSize + gap;
      if (popupY + height + gap > textBottom - wordHeight && below + height <= safe.y + safe.height) {
        popupY = below;
      }
      popupY = std::min(popupY, safe.y + safe.height - height);
    } else {
      popupY = safe.y;
    }
  }
  popupY = std::max(safe.y, popupY);
  return Rect{std::clamp(anchorX, safe.x, safe.x + safe.width - width), popupY, width, height};
}

// Vertical text: above the selection, below it, or the first spot down the page clear of both handles.
inline Rect actionsBesideColumns(const Rect safe, const Rect (&handles)[2], const int textTop, const int textBottom,
                                 const int width, const int height, const int gap, const int anchorX) {
  const int x = std::clamp(anchorX, safe.x, std::max(safe.x, safe.x + safe.width - width));
  const int lowest = std::max(safe.y, safe.y + safe.height - height);
  const auto fits = [&](const int y) {
    if (y < safe.y || y > lowest) return false;
    return std::none_of(std::begin(handles), std::end(handles), [&](const Rect& handle) {
      return handle.x < x + width && handle.x + handle.width > x && handle.y < y + height &&
             handle.y + handle.height > y;
    });
  };
  if (fits(textTop - height - gap)) return Rect{x, textTop - height - gap, width, height};
  if (fits(textBottom + gap)) return Rect{x, textBottom + gap, width, height};
  for (int y = lowest; y >= safe.y; y -= std::max(1, gap)) {
    if (fits(y)) return Rect{x, y, width, height};
  }
  return Rect{x, lowest, width, height};
}

inline Rect button(const Rect actions, const int index, const int padding, const int count = 3) {
  const int width = (actions.width - padding * (count + 1)) / count;
  return Rect{actions.x + padding + index * (width + padding), actions.y + padding, width,
              actions.height - padding * 2};
}

inline bool contains(const Rect rect, const int x, const int y) {
  return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
}

inline int actionAt(const Rect actions, const int padding, const int x, const int y, const int count = 3) {
  for (int i = 0; i < count; ++i) {
    if (contains(button(actions, i, padding, count), x, y)) return i;
  }
  return -1;
}
}  // namespace selectionGeometry
