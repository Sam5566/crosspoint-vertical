#include <gtest/gtest.h>

#include <string>

#include "lib/Epub/Epub/TextLanguage.h"

namespace {
std::string repeat(const std::string& text, const int times) {
  std::string all;
  for (int i = 0; i < times; ++i) all += text;
  return all;
}
std::string guess(const std::string& body, const size_t chunk = 7) {
  const std::string html =
      "<html><head><title>English title</title><style>p{color:red}</style></head><body class='x'>" + body;
  TextLanguage text;
  for (size_t i = 0; i < html.size(); i += chunk) {
    const std::string part = html.substr(i, chunk);
    if (!text.feed(reinterpret_cast<const uint8_t*>(part.data()), part.size())) break;
  }
  return text.tag() ? text.tag() : "";
}
}  // namespace

TEST(TextLanguage, RecognizesChineseAndJapanese) {
  for (const size_t chunk : {1, 7, 1024}) {
    EXPECT_EQ(guess(repeat("<p lang='en'>这是我们的国家，他说来了。</p>", 10), chunk), "zh-Hans");
    EXPECT_EQ(guess(repeat("<p>這是我們的國家，他說來了。&nbsp;</p>", 10), chunk), "zh-Hant");
    EXPECT_EQ(guess(repeat("<p>吾輩は猫である。名前はまだ無い。</p>", 10), chunk), "ja");
  }
}

TEST(TextLanguage, LeavesOtherBooksAlone) {
  EXPECT_EQ(guess(repeat("<p>The quick brown fox jumps over the lazy dog.</p>", 20)), "");
  EXPECT_EQ(guess(repeat("<p>The word 漢字 means Chinese characters.</p>", 20)), "");
  EXPECT_EQ(guess(repeat("<p>Быстрая лиса</p>", 20)), "");
  EXPECT_EQ(guess(repeat("<p>나는 고양이로소이다 大韓民國</p>", 20)), "");
  EXPECT_EQ(guess("<p>封面</p>"), "");  // too short to tell
  EXPECT_EQ(guess(""), "");
}

TEST(TextLanguage, AddsUpSeveralDocuments) {
  const std::string html = "<body><p>這是我們的國家，他說來了。</p>";
  TextLanguage text;
  for (int i = 0; i < 6; ++i) {
    text.restart();
    text.feed(reinterpret_cast<const uint8_t*>(html.data()), html.size());
  }
  EXPECT_STREQ(text.tag(), "zh-Hant");
}

TEST(TextLanguage, ReadsPlainText) {
  const std::string text = repeat("這是我們的國家，他說來了。", 10);
  TextLanguage language;
  language.startText();
  language.feed(reinterpret_cast<const uint8_t*>(text.data()) + 1, text.size() - 1);  // cut inside a character
  EXPECT_STREQ(language.tag(), "zh-Hant");
}

TEST(TextLanguage, OneChapterDoesNotDecideForTheBook) {
  const std::string chinese = "<body>" + repeat("<p>這是我們的國家，他說來了。</p>", 40);
  const std::string english = "<body>" + repeat("<p>The quick brown fox jumps over the lazy dog.</p>", 20);
  TextLanguage text;
  for (const auto& html : {chinese, english, english}) {
    text.restart();
    text.feed(reinterpret_cast<const uint8_t*>(html.data()), html.size());
  }
  EXPECT_EQ(text.tag(), nullptr);
}

TEST(TextLanguage, SkipsCodeAndReadsNumericCharacters) {
  EXPECT_EQ(guess("<style>p { color: red; font-family: serif; } a > b { margin: 0 }</style><script>if (a<b) "
                  "{ run(); }</script>" +
                      repeat("<p>這是我們的國家，他說來了。</p>", 10),
                  7),
            "zh-Hant");
  EXPECT_EQ(guess(repeat("&#x9019;&#26159;&#x6211;&#x5011;&amp;", 20), 3), "zh-Hant");
}

TEST(TextLanguage, ReadsUtf16) {
  const std::u16string html = u"\uFEFF<html><body><p>";
  const std::u16string line = u"吾輩は猫である。名前はまだ無い。";
  for (const bool little : {true, false}) {
    std::string bytes;
    std::u16string all = html;
    for (int i = 0; i < 10; ++i) all += line;
    for (const char16_t unit : all) {
      const char low = static_cast<char>(unit & 0xFF);
      const char high = static_cast<char>(unit >> 8);
      bytes += little ? low : high;
      bytes += little ? high : low;
    }
    TextLanguage text;
    text.feed(reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size());
    EXPECT_STREQ(text.tag(), "ja");
  }
}
