#include <gtest/gtest.h>

#include "lib/Epub/Epub/BookScript.h"

TEST(BookScript, GroupsLanguageTags) {
  for (const char* tag : {"ja", "JA", "ja-JP", "ja_JP", "jpn", " ja\n"})
    EXPECT_EQ(bookScript(tag), BookScript::Japanese) << tag;
  for (const char* tag : {"zh-TW", "zh_tw", "zh-HK", "zh-MO", "zh-Hant", "zh-Hant-CN", "zho-Hant", "zh-yue", "yue"})
    EXPECT_EQ(bookScript(tag), BookScript::TraditionalChinese) << tag;
  for (const char* tag : {"zh", "zh-CN", "zh-Hans", "zh-Hans-HK", "zh_Hans_TW", "chi", "cmn"})
    EXPECT_EQ(bookScript(tag), BookScript::SimplifiedChinese) << tag;
  for (const char* tag : {"en", "en-US", "EN_gb", "eng", "en-TW", "fr", "de-AT", "es", "vi", "pt_BR", "la", "FIL", "ru",
                          "el", "ar", "jav", "zha"})
    EXPECT_EQ(bookScript(tag), BookScript::Alphabet) << tag;
  for (const char* tag : {"", "ko", "ko-KR", "kor", "und", "mul", "j", "e ", "-", "english"})
    EXPECT_EQ(bookScript(tag), BookScript::Other) << tag;
}
