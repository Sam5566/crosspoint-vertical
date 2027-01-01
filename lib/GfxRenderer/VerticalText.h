#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "GlyphBitmap.h"

// Glyph rules for vertical text (columns top to bottom, right to left). Lines are laid out
// horizontally and drawn in a frame turned 90 degrees clockwise, so Latin text lies on its
// side by itself; CJK glyphs are turned back upright here. No dependency on GfxRenderer, so
// the host tests exercise the rules directly.
namespace verticalText {

enum class Placement : uint8_t {
  Sideways,    // turns with the line: Latin, digits, brackets, dashes
  Upright,     // kanji, kana, Hangul, full-width forms
  Corner,      // 、。 move to the top right of the cell
  SmallKana,   // っゃゅょ move toward the top right
  VoicedMark,  // combining dakuten and handakuten, in the top right of the cell of their base
  Centered,    // Taiwan and Hong Kong set ，。 in the middle of the cell
};

struct CodepointRange {
  uint32_t first;
  uint32_t last;
};

// Upright by default (UAX #50 U, Tu and Tr). Latin-1 signs stay sideways with the text around them.
inline constexpr CodepointRange UPRIGHT[] = {
    {0x02EA, 0x02EB},   {0x1100, 0x11FF},   {0x2016, 0x2016},   {0x2020, 0x2021},   {0x2030, 0x2031}, {0x203B, 0x203C},
    {0x2042, 0x2042},   {0x2047, 0x2049},   {0x2051, 0x2051},   {0x2100, 0x2101},   {0x2103, 0x2109}, {0x210F, 0x210F},
    {0x2113, 0x2114},   {0x2116, 0x2117},   {0x211E, 0x2123},   {0x2150, 0x218F},   {0x221E, 0x221E}, {0x2234, 0x2235},
    {0x2300, 0x2307},   {0x230C, 0x231F},   {0x2324, 0x2328},   {0x23CF, 0x23CF},   {0x23E9, 0x23FA}, {0x2460, 0x24FF},
    {0x25A0, 0x2767},   {0x2776, 0x2793},   {0x2B12, 0x2B2F},   {0x2B50, 0x2B59},   {0x2E80, 0xA4CF}, {0xA960, 0xA97F},
    {0xAC00, 0xD7FF},   {0xE000, 0xFAFF},   {0xFE10, 0xFE1F},   {0xFE30, 0xFE57},   {0xFF01, 0xFF60}, {0xFFE0, 0xFFE7},
    {0x16FE0, 0x18D8F}, {0x1AFF0, 0x1B2FF}, {0x1F000, 0x1FAFF}, {0x20000, 0x3FFFD},
};

// Exceptions inside UPRIGHT that turn with the line.
inline constexpr CodepointRange SIDEWAYS[] = {
    {0x261A, 0x261F}, {0x3008, 0x3011}, {0x3014, 0x301F}, {0x3030, 0x3030}, {0x30A0, 0x30A0},
    {0x30FC, 0x30FC}, {0xFE58, 0xFE58}, {0xFF08, 0xFF09}, {0xFF0D, 0xFF0D}, {0xFF1C, 0xFF1E},
    {0xFF3B, 0xFF3B}, {0xFF3D, 0xFF3D}, {0xFF3F, 0xFF3F}, {0xFF5B, 0xFF60}, {0xFFE3, 0xFFE3},
};

template <size_t N>
constexpr bool inRanges(const CodepointRange (&ranges)[N], const uint32_t cp) {
  size_t low = 0;
  size_t high = N;
  while (low < high) {
    const size_t mid = (low + high) / 2;
    if (cp > ranges[mid].last)
      low = mid + 1;
    else
      high = mid;
  }
  return low < N && cp >= ranges[low].first;
}

constexpr bool isSmallKana(const uint32_t cp) {
  switch (cp) {
    case 0x3041:
    case 0x3043:
    case 0x3045:
    case 0x3047:
    case 0x3049:
    case 0x3063:
    case 0x3083:
    case 0x3085:
    case 0x3087:
    case 0x308E:
    case 0x3095:
    case 0x3096:
    case 0x30A1:
    case 0x30A3:
    case 0x30A5:
    case 0x30A7:
    case 0x30A9:
    case 0x30C3:
    case 0x30E3:
    case 0x30E5:
    case 0x30E7:
    case 0x30EE:
    case 0x30F5:
    case 0x30F6:
      return true;
    default:
      return cp >= 0x31F0 && cp <= 0x31FF;
  }
}

// centeredPunctuation: Traditional Chinese convention for ，。、．；：？！.
constexpr Placement placementFor(const uint32_t cp, const bool centeredPunctuation) {
  if (cp < 0x02EA) return Placement::Sideways;
  switch (cp) {
    case 0x3001:
    case 0x3002:
    case 0xFF0C:
    case 0xFF0E:
      return centeredPunctuation ? Placement::Centered : Placement::Corner;
    case 0xFF1A:
    case 0xFF1B:
      // Japanese type turns the colon with the line.
      if (centeredPunctuation) return Placement::Centered;
      return cp == 0xFF1A ? Placement::Sideways : Placement::Upright;
    case 0xFF01:
    case 0xFF1F:
      return centeredPunctuation ? Placement::Centered : Placement::Upright;
    default:
      break;
  }
  if (cp == 0x3099 || cp == 0x309A) return Placement::VoicedMark;
  if (isSmallKana(cp)) return Placement::SmallKana;
  return inRanges(UPRIGHT, cp) && !inRanges(SIDEWAYS, cp) ? Placement::Upright : Placement::Sideways;
}

// Ink box of a glyph in pixels, as drawn (after any scaling).
struct Ink {
  int left;
  int top;  // above the baseline
  int width;
  int height;
};

// Share of the em box above the baseline in CJK fonts.
constexpr int ascentShare(const int em) { return (em * 88 + 50) / 100; }

// Distance from the baseline to the middle of the column, where dashes and strikethrough run.
constexpr int axisAboveBaseline(const int em) { return ascentShare(em) - em / 2; }

// Baseline of an annotation set at half size beside a column: its cell stands a hair off the column's cell.
constexpr int rubyRise(const int em, const int rubyEm) {
  return ascentShare(em) + rubyEm - ascentShare(rubyEm) + std::max(1, em / 14);
}

constexpr bool isDash(const uint32_t cp) { return cp == 0x2014 || cp == 0x2015; }

// Frame of an upright glyph whose ink starts at (across, down) from the left and top edges of its cell.
constexpr glyphBitmap::Frame frameInCell(const int across, const int down, const int cursorX, const int baselineY,
                                         const int em) {
  return {cursorX + down, baselineY + (em - ascentShare(em)) - 1 - across, 0, -1, 1, 0};
}

// Frame that draws a glyph upright in the turned line. (cursorX, baselineY) is the pen in
// line coordinates: x runs down the column, y runs leftward. em is the full-width cell; a
// narrower advance is a symbol without a cell of its own, centered on the column.
constexpr glyphBitmap::Frame uprightFrame(const Placement placement, const int cursorX, const int baselineY,
                                          const Ink ink, const int advance, const int em) {
  int across = ink.left;                 // from the left edge of the cell
  int down = ascentShare(em) - ink.top;  // from the top edge of the cell
  switch (placement) {
    case Placement::Corner:
      across = std::max(0, em - across - ink.width);
      down = (em * 11 + 50) / 100;
      break;
    case Placement::VoicedMark:
      across = em - ink.width;
      down = 0;
      break;
    case Placement::SmallKana:
      across += (em * 11 + 50) / 100;
      down -= (em * 10 + 50) / 100;
      break;
    case Placement::Centered:
      across = (em - ink.width) / 2;
      down = (em - ink.height) / 2;
      break;
    default:
      if (advance * 10 < em * 9) {
        across = (em - ink.width) / 2;
        down = (advance - ink.height) / 2;
      }
      break;
  }
  return frameInCell(across, down, cursorX, baselineY, em);
}

// Books typeset for vertical print can use the vertical presentation forms (﹁﹂︱︵︶), which
// reader fonts rarely contain. Vertical drawing turns the ordinary character itself, so the
// ordinary character is stored instead. Returns cp when it is not such a form.
constexpr uint32_t baseCharacter(const uint32_t cp) {
  constexpr uint16_t FE10[] = {0xFF0C, 0x3001, 0x3002, 0xFF1A, 0xFF1B, 0xFF01, 0xFF1F, 0x3016, 0x3017, 0x2026};
  constexpr uint16_t FE30[] = {0x2025, 0x2014, 0x2013, 0xFF3F, 0xFE34, 0xFF08, 0xFF09, 0xFF5B, 0xFF5D,
                               0x3014, 0x3015, 0x3010, 0x3011, 0x300A, 0x300B, 0x3008, 0x3009, 0x300C,
                               0x300D, 0x300E, 0x300F, 0xFE45, 0xFE46, 0xFF3B, 0xFF3D};
  if (cp >= 0xFE10 && cp <= 0xFE19) return FE10[cp - 0xFE10];
  if (cp >= 0xFE30 && cp <= 0xFE48) return FE30[cp - 0xFE30];
  return cp;
}

// One or two digits that stand upright in one cell of the column (12月). previous and next are the
// neighboring characters, 0 if there is none: a number inside Latin text turns with it.
constexpr bool isUprightNumber(const std::string_view word, const uint32_t previous, const uint32_t next) {
  if (word.empty() || word.size() > 2) return false;
  for (const char c : word) {
    if (c < '0' || c > '9') return false;
  }
  const auto fits = [](const uint32_t cp) { return cp == 0 || cp >= 0x2010; };
  return fits(previous) && fits(next);
}

// One or two digits with only CJK punctuation around them (「12、): their bytes inside the token.
struct NumberSpan {
  size_t start = 0;
  size_t length = 0;
};
constexpr NumberSpan numberInPunctuation(const std::string_view token) {
  NumberSpan span;
  for (size_t i = 0; i < token.size(); ++i) {
    const auto byte = static_cast<unsigned char>(token[i]);
    if (byte >= '0' && byte <= '9') {
      if (span.length == 0) span.start = i;
      if (span.start + span.length != i || ++span.length > 2) return {};
    } else if (byte < 0x80 || (byte >= 0xC0 && byte < 0xE2)) {
      return {};  // Latin text turns with the line
    }
  }
  return span;
}

// Applies baseCharacter() to UTF-8 text in place; both sides take three bytes.
inline void normalizePresentationForms(char* text) {
  for (auto* p = reinterpret_cast<unsigned char*>(text); *p; ++p) {
    if (p[0] != 0xEF || (p[1] != 0xB8 && p[1] != 0xB9)) continue;
    if ((p[2] & 0xC0) != 0x80) continue;
    const uint32_t cp = 0xF000u | (p[1] & 0x3Fu) << 6 | (p[2] & 0x3Fu);
    const uint32_t base = baseCharacter(cp);
    if (base != cp) {
      p[0] = static_cast<unsigned char>(0xE0 | base >> 12);
      p[1] = static_cast<unsigned char>(0x80 | (base >> 6 & 0x3F));
      p[2] = static_cast<unsigned char>(0x80 | (base & 0x3F));
    }
    p += 2;
  }
}

}  // namespace verticalText
