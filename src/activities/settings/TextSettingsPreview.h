#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "CrossPointSettings.h"
#include "components/themes/BaseTheme.h"

class GfxRenderer;
class TextBlock;

namespace textsettings {

// What the sample shows: the script picks the text, and vertical text runs in columns inside the pane.
struct PreviewSample {
  CrossPointSettings::OpenBook book;
  bool vertical = false;
};

// Settings + geometry that determine the laid-out lines; used to invalidate the cache.
struct PreviewKey {
  int fontId = -1;
  int fontPointSize = -1;
  int screenMargin = -1;
  int textWidth = -1;
  const char* text = nullptr;
  bool vertical = false;
  float lineCompression = -1.0f;
  uint8_t alignment = 0xFF;
  bool extraParagraphSpacing = false;
  uint8_t paragraphIndentSpaces = 2;
  int8_t characterSpacing = 0;
  uint8_t wordSpacingPercent = 100;
  bool focusReading = false;
  bool hyphenation = false;
  bool operator==(const PreviewKey&) const = default;
};

// Cached engine preview lines + the key that produced them
struct PreviewLayout {
  PreviewLayout();
  ~PreviewLayout();

  std::vector<std::unique_ptr<TextBlock>> lines;
  PreviewKey key;
};

// Draws the sample-text pane via the reader engine, reusing layout across redraws.
// The caption is borrowed for this draw; only the sample layout is cached.
void renderPreview(GfxRenderer& renderer, PreviewLayout& layout, const PreviewSample& sample, int previewPadding,
                   int labelGap, Rect bounds, const char* caption);

}  // namespace textsettings
