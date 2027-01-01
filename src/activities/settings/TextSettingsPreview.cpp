#include "TextSettingsPreview.h"

#include <EpdFontFamily.h>
#include <Epub/ParsedText.h>
#include <Epub/blocks/BlockStyle.h>
#include <Epub/blocks/TextBlock.h>
#include <FontCacheManager.h>
#include <GfxRenderer.h>
#include <I18n.h>
#include <Utf8.h>

#include <algorithm>
#include <string>
#include <utility>

#include "CrossPointSettings.h"
#include "fontIds.h"

namespace textsettings {

PreviewLayout::PreviewLayout() = default;
PreviewLayout::~PreviewLayout() = default;

namespace {

// Map the paragraph-alignment setting to the engine's CssTextAlign (BOOK_STYLE = justified)
CssTextAlign toCssAlign(uint8_t align) {
  if (align == CrossPointSettings::BOOK_STYLE) return CssTextAlign::Justify;
  return static_cast<CssTextAlign>(align);
}

// Not translated: they show the script of the book, whatever the menu language is.
constexpr char JAPANESE_SAMPLE[] =
    "吾輩は猫である。名前はまだ無い。どこで生れたかとんと見当がつかぬ。ただニャーニャー泣いていた事だけは記憶している"
    "。";
// Written the same in Traditional and Simplified Chinese.
constexpr char CHINESE_SAMPLE[] =
    "小山下有一口古井，井水清明。老人笑道：「今天的月色真好！」孩子抬起了小手，指向天上的明月。";

const char* sampleText(const BookScript script) {
  switch (script) {
    case BookScript::Japanese:
      return JAPANESE_SAMPLE;
    case BookScript::TraditionalChinese:
    case BookScript::SimplifiedChinese:
      return CHINESE_SAMPLE;
    default:
      return I18N.get(StrId::STR_FONT_PREVIEW_TEXT);
  }
}

// Lay the sample text out through the reader engine into layout.lines
void relayout(PreviewLayout& layout, const GfxRenderer& renderer, int fontId, int textWidth, const char* text,
              const bool vertical) {
  layout.lines.clear();

  BlockStyle style;
  style.alignment = toCssAlign(SETTINGS.paragraphAlignment);
  style.textAlignDefined = true;  // honor the user's choice; RTL auto-detected from text

  ParsedText parsed(SETTINGS.hyphenationEnabled != 0, SETTINGS.focusReadingEnabled != 0, style,
                    SETTINGS.paragraphIndentSpaces, vertical);

  // Feed one space-separated word at a time; addWord handles NFC/CJK/RTL/focus splitting
  std::string word;
  for (const char* p = text;; p++) {
    if (*p == ' ' || *p == '\0') {
      if (!word.empty()) {
        parsed.addWord(word, EpdFontFamily::REGULAR);
        word.clear();
      }
      if (*p == '\0') break;
    } else {
      word.push_back(*p);
    }
  }

  parsed.layoutAndExtractLines(
      renderer, fontId, static_cast<uint16_t>(textWidth),
      [&layout](std::unique_ptr<TextBlock> line, uint32_t) { layout.lines.push_back(std::move(line)); }, true,
      SETTINGS.getCharacterSpacing(), SETTINGS.wordSpacing);
}

}  // namespace

void renderPreview(GfxRenderer& renderer, PreviewLayout& layout, const PreviewSample& sample, int previewPadding,
                   int labelGap, Rect bounds, const char* caption) {
  const int top = bounds.y;
  const int height = bounds.height;
  const int left = bounds.x + previewPadding;
  const int width = bounds.width - (previewPadding * 2);
  if (width <= 0 || height <= 0) return;

  const int labelH = renderer.getTextHeight(UI_10_FONT_ID);
  const int labelReserved = labelH + labelGap + previewPadding;

  const int labelY = top + height - previewPadding - labelH;
  renderer.drawText(UI_10_FONT_ID, left, labelY, caption);

  const int fontId = SETTINGS.getReaderFontId();
  if (fontId == 0) return;

  const int lineH = renderer.getTextHeight(fontId);
  if (lineH <= 0) return;

  // Lines run along the pane, or down it in vertical text.
  const int areaLeft = left + SETTINGS.screenMargin;
  const int areaWidth = width - 2 * SETTINGS.screenMargin;
  const int areaTop = top + previewPadding;
  const int areaHeight = height - labelReserved - previewPadding;
  const int textWidth = sample.vertical ? areaHeight : areaWidth;
  if (areaWidth <= 0 || textWidth <= 0) return;

  // A font without the book's characters shows its Latin ones instead of a row of boxes.
  const char* text = sampleText(sample.book.script);
  const auto font = renderer.getFontMap().find(fontId);
  const auto* first = reinterpret_cast<const unsigned char*>(text);
  if (font != renderer.getFontMap().end() && !font->second.hasCodepoint(utf8NextCodepoint(&first))) {
    text = sampleText(BookScript::Alphabet);
  }
  const float compression = SETTINGS.lineCompressionFor(sample.book, sample.vertical);
  const int lineAdvance = std::max(1, renderer.getLineHeight(fontId, compression));
  const int paragraphGap = SETTINGS.extraParagraphSpacing ? lineAdvance / 2 : 0;

  // Re-lay-out (and re-prewarm glyphs) only when a layout-affecting setting or the
  // geometry changed; else reuse the cache. The prewarm inputs are (fontId,
  // sample text, styleMask<-focusReading), all of which are key fields, so a matching
  // key means an identical prewarm call. This relies on nothing else evicting the SD
  // glyph cache while this activity is up — true today: the only evictor is
  // FontCacheManager::PrewarmScope, used solely by the reader/dictionary activities.
  const PreviewKey key{.fontId = fontId,
                       .fontPointSize = SETTINGS.fontPointSize,
                       .screenMargin = SETTINGS.screenMargin,
                       .textWidth = textWidth,
                       .text = text,
                       .vertical = sample.vertical,
                       .lineCompression = compression,
                       .alignment = SETTINGS.paragraphAlignment,
                       .extraParagraphSpacing = SETTINGS.extraParagraphSpacing != 0,
                       .paragraphIndentSpaces = SETTINGS.paragraphIndentSpaces,
                       .characterSpacing = SETTINGS.getCharacterSpacing(),
                       .wordSpacingPercent = SETTINGS.wordSpacing,
                       .focusReading = SETTINGS.focusReadingEnabled != 0,
                       .hyphenation = SETTINGS.hyphenationEnabled != 0};
  if (key != layout.key) {
    if (auto* fcm = renderer.getFontCacheManager()) {
      fcm->prewarmCache(fontId, text, SETTINGS.focusReadingEnabled ? 0x03 : 0x01);
    }
    relayout(layout, renderer, fontId, textWidth, text, sample.vertical);
    layout.key = key;
  }

  // Draw the sample twice so the paragraph gap is visible
  const auto drawLines = [&](const int x, int y, const int limit) {
    for (int paragraph = 0; paragraph < 2; paragraph++) {
      for (const auto& line : layout.lines) {
        if (y + lineH > limit) return;
        line->render(renderer, fontId, x, y);
        y += lineAdvance;
      }
      y += paragraphGap;
    }
  };
  if (!sample.vertical) {
    drawLines(areaLeft, areaTop, areaTop + areaHeight);
    return;
  }
  // The turned frame counts from the right edge of the screen.
  const int inset = renderer.getScreenWidth() - areaLeft - areaWidth;
  // A word longer than a short pane must not run into the caption.
  const auto [clipX, clipY, clipWidth, clipHeight] = renderer.getClipRect();
  renderer.setClipRect(clipX, clipY, clipWidth, std::max(0, std::min(clipY + clipHeight, labelY) - clipY));
  {
    GfxRenderer::VerticalTextScope scope(renderer, sample.book.script == BookScript::TraditionalChinese);
    drawLines(areaTop, inset, inset + areaWidth);
  }
  renderer.setClipRect(clipX, clipY, clipWidth, clipHeight);
}

}  // namespace textsettings
