#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "lib/GfxRenderer/VerticalText.h"

using verticalText::Placement;
using verticalText::placementFor;

TEST(VerticalText, RangesAreSortedForBinarySearch) {
  const auto sorted = [](const auto& ranges) {
    for (size_t i = 0; i < std::size(ranges); ++i) {
      if (ranges[i].first > ranges[i].last) return false;
      if (i > 0 && ranges[i - 1].last >= ranges[i].first) return false;
    }
    return true;
  };
  EXPECT_TRUE(sorted(verticalText::UPRIGHT));
  EXPECT_TRUE(sorted(verticalText::SIDEWAYS));
}

TEST(VerticalText, KanjiKanaAndHangulStandUpright) {
  for (const uint32_t cp : {0x6F22u, 0x3042u, 0x30A2u, 0xD55Cu, 0x3005u, 0x20BB7u, 0xFF11u, 0xFF21u, 0x2460u, 0x203Bu})
    EXPECT_EQ(placementFor(cp, false), Placement::Upright) << std::hex << cp;
}

TEST(VerticalText, LatinDigitsBracketsAndDashesTurnSideways) {
  for (const uint32_t cp : {uint32_t{'A'}, uint32_t{'7'}, 0xE9u, 0x300Cu, 0x300Du, 0xFF08u, 0x3010u, 0x30FCu, 0x2014u,
                            0x2026u, 0x301Cu, 0xFF5Eu, 0xFF1Du, 0x2192u})
    EXPECT_EQ(placementFor(cp, false), Placement::Sideways) << std::hex << cp;
}

TEST(VerticalText, PunctuationFollowsTheBookLanguage) {
  for (const uint32_t cp : {0x3001u, 0x3002u, 0xFF0Cu, 0xFF0Eu}) {
    EXPECT_EQ(placementFor(cp, false), Placement::Corner);
    EXPECT_EQ(placementFor(cp, true), Placement::Centered);
  }
  EXPECT_EQ(placementFor(0xFF1A, false), Placement::Sideways);
  EXPECT_EQ(placementFor(0xFF1A, true), Placement::Centered);
  EXPECT_EQ(placementFor(0x3063, false), Placement::SmallKana);
}

// Screen position of a glyph's ink inside its cell: x from the cell's left edge, y from its top.
struct CellPosition {
  int x;
  int y;
};
CellPosition inCell(const Placement placement, const verticalText::Ink ink, const int em) {
  const auto frame = verticalText::uprightFrame(placement, 0, 0, ink, em, em);
  EXPECT_EQ(frame.dxX, 0);
  EXPECT_EQ(frame.dxY, -1);
  EXPECT_EQ(frame.dyX, 1);
  EXPECT_EQ(frame.dyY, 0);
  const int cellLeft = em - verticalText::ascentShare(em) - 1;  // y of the leftmost pixel column
  return {cellLeft - frame.y, frame.x};
}

TEST(VerticalText, PlacesInkInTheCell) {
  constexpr int em = 100;
  const auto kanji = inCell(Placement::Upright, {5, 83, 90, 88}, em);
  EXPECT_EQ(kanji.x, 5);
  EXPECT_EQ(kanji.y, 5);
  // 。 sits in the bottom left of a horizontal cell and moves to the top right.
  const auto fullStop = inCell(Placement::Corner, {6, 16, 24, 24}, em);
  EXPECT_EQ(fullStop.x, 70);
  EXPECT_EQ(fullStop.y, 11);
  const auto centered = inCell(Placement::Centered, {6, 16, 24, 24}, em);
  EXPECT_EQ(centered.x, 38);
  EXPECT_EQ(centered.y, 38);
  const auto smallKana = inCell(Placement::SmallKana, {15, 50, 60, 50}, em);
  EXPECT_EQ(smallKana.x, 26);
  EXPECT_EQ(smallKana.y, 28);
}

TEST(VerticalText, CombiningVoicedMarksTakeTheTopRightCorner) {
  for (const uint32_t cp : {0x3099u, 0x309Au}) EXPECT_EQ(placementFor(cp, false), Placement::VoicedMark);
  const auto mark = inCell(Placement::VoicedMark, {-20, 90, 18, 16}, 100);
  EXPECT_EQ(mark.x, 82);
  EXPECT_EQ(mark.y, 0);
}

TEST(VerticalText, RubyCellStandsJustOffTheCellOfItsBase) {
  constexpr int em = 100, ruby = 50;
  const int rubyBaseline = -verticalText::rubyRise(em, ruby);
  EXPECT_EQ(rubyBaseline + ruby - verticalText::ascentShare(ruby), -verticalText::ascentShare(em) - 7);
  EXPECT_EQ(verticalText::axisAboveBaseline(em), 38);
}

TEST(VerticalText, NarrowSymbolsAreCenteredOnTheColumn) {
  const auto frame = verticalText::uprightFrame(Placement::Upright, 0, 0, {2, 40, 40, 40}, 50, 100);
  EXPECT_EQ(frame.x, 5);        // centered in its own advance
  EXPECT_EQ(frame.y, 11 - 30);  // and across the full column
}

TEST(VerticalText, PresentationFormsBecomeOrdinaryCharacters) {
  std::string text = "\uFE41\u6F22\uFE42\uFE31\uFE35A\uFE36\uFE12\uFE3B";
  verticalText::normalizePresentationForms(text.data());
  EXPECT_EQ(text, "\u300C\u6F22\u300D\u2014\uFF08A\uFF09\u3002\u3010");
  std::string unchanged = "\uFF08\uFE45 plain \U0001F600\u20AC";
  const std::string before = unchanged;
  verticalText::normalizePresentationForms(unchanged.data());
  EXPECT_EQ(unchanged, before);
  std::string truncated = "a\xEF\xB9";
  verticalText::normalizePresentationForms(truncated.data());
  EXPECT_EQ(truncated, "a\xEF\xB9");
}

TEST(VerticalText, FindsShortNumbersBesidePunctuation) {
  const auto number = [](const std::string_view token) {
    const auto span = verticalText::numberInPunctuation(token);
    return std::string(token.substr(span.start, span.length));
  };
  EXPECT_EQ(number("12\u3001"), "12");
  EXPECT_EQ(number("\u300C5\uFF1A"), "5");
  EXPECT_EQ(number("12"), "12");
  EXPECT_EQ(number("123\u3001"), "");
  EXPECT_EQ(number("1\u30012"), "");
  EXPECT_EQ(number("1.5\u3001"), "");
  EXPECT_EQ(number("12\u00B0"), "");
  EXPECT_EQ(number("\u3001"), "");
}

TEST(VerticalText, ShortNumbersStandUprightOutsideLatinText) {
  EXPECT_TRUE(verticalText::isUprightNumber("12", 0x7B2C, 0x7AE0));
  EXPECT_TRUE(verticalText::isUprightNumber("5", 0, 0x6708));
  EXPECT_TRUE(verticalText::isUprightNumber("25", 0x6708, 0));
  EXPECT_FALSE(verticalText::isUprightNumber("2024", 0, 0x5E74));
  EXPECT_FALSE(verticalText::isUprightNumber("1a", 0, 0));
  EXPECT_FALSE(verticalText::isUprightNumber("", 0, 0));
  EXPECT_FALSE(verticalText::isUprightNumber("12", 'n', 0x6708));
  EXPECT_FALSE(verticalText::isUprightNumber("12", 0x6708, 'd'));
}
