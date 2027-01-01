#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

// Groups book languages by how their text is set, for the reader's text direction and screen rotation.
// Alphabet: words are strings of letters (English, Russian, Arabic), so longer lines read better.
enum class BookScript : uint8_t { Japanese, TraditionalChinese, SimplifiedChinese, Alphabet, Other };

// tag: the book's dc:language, such as "ja", "zh-TW" or "zh_Hans_CN". Plain "zh" counts as Simplified.
constexpr BookScript bookScript(std::string_view tag) {
  const auto lower = [](const char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
  const auto same = [&lower](const std::string_view text, const std::string_view word) {
    if (text.size() != word.size()) return false;
    for (size_t i = 0; i < text.size(); ++i) {
      if (lower(text[i]) != word[i]) return false;
    }
    return true;
  };
  const auto nextPart = [&tag] {
    const size_t end = tag.find_first_of("-_");
    const std::string_view part = tag.substr(0, end);
    tag = end == std::string_view::npos ? std::string_view{} : tag.substr(end + 1);
    return part;
  };
  while (!tag.empty() && (tag.front() == ' ' || tag.front() == '\n' || tag.front() == '\t')) tag.remove_prefix(1);
  while (!tag.empty() && (tag.back() == ' ' || tag.back() == '\n' || tag.back() == '\t')) tag.remove_suffix(1);

  const std::string_view language = nextPart();
  if (same(language, "ja") || same(language, "jpn")) return BookScript::Japanese;
  if (same(language, "yue")) return BookScript::TraditionalChinese;
  if (!same(language, "zh") && !same(language, "zho") && !same(language, "chi") && !same(language, "cmn")) {
    // Korean is set in syllable blocks; und, mul and zxx name no language.
    for (const std::string_view other : {"ko", "kor", "und", "mul", "zxx"}) {
      if (same(language, other)) return BookScript::Other;
    }
    return language.size() == 2 || language.size() == 3 ? BookScript::Alphabet : BookScript::Other;
  }
  // The first subtag that names a script or region decides: zh-Hans-HK is Simplified.
  while (!tag.empty()) {
    const std::string_view part = nextPart();
    if (same(part, "hans") || same(part, "cn") || same(part, "sg")) return BookScript::SimplifiedChinese;
    if (same(part, "hant") || same(part, "tw") || same(part, "hk") || same(part, "mo") || same(part, "yue")) {
      return BookScript::TraditionalChinese;
    }
  }
  return BookScript::SimplifiedChinese;
}
