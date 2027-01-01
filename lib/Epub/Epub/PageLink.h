#pragma once

#include <algorithm>
#include <cstdint>

#include "FootnoteEntry.h"

// One laid-out internal EPUB link. Coordinates are relative to the page origin;
// the reader adds its oriented margins when hit-testing the displayed page.
struct PageLink {
  char href[FOOTNOTE_HREF_LEN];
  int16_t x = 0;
  int16_t y = 0;
  int16_t width = 0;
  int16_t height = 0;

  // Zero the whole buffer: Page::serialize writes all of href, not just the string.
  PageLink() : href{} {}

  // minSize applies along the line: to the height on a vertical page.
  bool contains(const int pageX, const int pageY, const int slop, const int minSize,
                const bool vertical = false) const {
    const int slopX = vertical ? slop : std::max(slop, (minSize - width) / 2);
    const int slopY = vertical ? std::max(slop, (minSize - height) / 2) : slop;
    return pageX >= x - slopX && pageX < x + width + slopX && pageY >= y - slopY && pageY < y + height + slopY;
  }
};
