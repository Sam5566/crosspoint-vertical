#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string_view>

// Guesses whether a book is Chinese or Japanese from a sample of its XHTML, for books whose
// dc:language is wrong or missing. Feed chunks until it returns false; keeps no text.
class TextLanguage {
 public:
  static constexpr uint32_t ENOUGH = 600;        // letters
  static constexpr uint32_t PER_DOCUMENT = 200;  // so that one chapter does not decide for the book
  static constexpr uint32_t MIN_LETTERS = 60;

  // Start of another document of the same book.
  void restart() {
    state = State::BeforeBody;
    matched = 0;
    pending = 0;
    limit = letters + PER_DOCUMENT;
    encoding = Encoding::Unknown;
    halfPair = false;
    inCode = false;
  }

  // For plain text, which has no <body>.
  void startText() { state = State::Text; }

  bool feed(const uint8_t* data, const size_t size) {
    for (size_t i = 0; i < size && letters < limit; ++i) feedEncoded(data[i]);
    return letters < limit;
  }

  bool enough() const { return letters >= ENOUGH; }
  bool tooLittle() const { return letters < MIN_LETTERS; }

  // "ja", "zh-Hant" or "zh-Hans"; null unless most letters are Chinese characters or kana.
  const char* tag() const {
    if (letters < MIN_LETTERS || (han + kana) * 2 <= letters) return nullptr;
    // Japanese prose is about half kana; a Chinese book may quote a little.
    if (kana * 10 >= han + kana) return "ja";
    return traditional > simplified ? "zh-Hant" : "zh-Hans";
  }

 private:
  enum class State : uint8_t { BeforeBody, Text, TagName, Tag, Entity, Code };
  enum class Encoding : uint8_t { Unknown, Utf8, Utf16Little, Utf16Big };
  Encoding encoding = Encoding::Unknown;
  uint8_t firstByte = 0;  // of a UTF-16 pair
  bool halfPair = false;
  bool inCode = false;
  uint8_t nameLength = 0;
  char name[6] = {};  // start of the tag's name
  State state = State::BeforeBody;
  uint8_t matched = 0;  // bytes of "<body" seen
  uint8_t pending = 0;  // UTF-8 bytes still to come
  uint32_t codepoint = 0;
  uint32_t letters = 0;
  uint32_t limit = ENOUGH;
  uint32_t han = 0;
  uint32_t kana = 0;
  uint32_t simplified = 0;
  uint32_t traditional = 0;

  // Chapters in UTF-16 start with a byte order mark.
  void feedEncoded(const uint8_t byte) {
    if (encoding == Encoding::Unknown) {
      if (!halfPair && byte != 0xFF && byte != 0xFE) {
        encoding = Encoding::Utf8;
      } else if (!halfPair) {
        firstByte = byte;
        halfPair = true;
        return;
      } else {
        halfPair = false;
        encoding = firstByte == 0xFF && byte == 0xFE   ? Encoding::Utf16Little
                   : firstByte == 0xFE && byte == 0xFF ? Encoding::Utf16Big
                                                       : Encoding::Utf8;
        return;
      }
    }
    if (encoding == Encoding::Utf8) return feedByte(byte);
    halfPair = !halfPair;
    if (halfPair) {
      firstByte = byte;
      return;
    }
    const uint32_t unit = encoding == Encoding::Utf16Little ? byte << 8 | firstByte : firstByte << 8 | byte;
    if (unit < 0x80) {
      feedByte(static_cast<uint8_t>(unit));
    } else if (state == State::Text) {
      count(unit);
    }
  }

  void feedByte(const uint8_t byte) {
    switch (state) {
      case State::BeforeBody: {
        static constexpr char BODY[] = "<body";
        const char lower = byte >= 'A' && byte <= 'Z' ? static_cast<char>(byte + 32) : static_cast<char>(byte);
        matched = lower == BODY[matched] ? matched + 1 : lower == '<' ? 1 : 0;
        if (matched == sizeof(BODY) - 1) state = State::Tag;
        return;
      }
      case State::TagName:
        if (inCode && nameLength == 0 && byte != '/') {
          state = State::Code;  // a "less than" sign
          return;
        }
        if (nameLength < sizeof(name) && byte > ' ' && byte != '>') {
          name[nameLength++] = static_cast<char>(byte | 0x20);
          return;
        }
        state = State::Tag;
        [[fallthrough]];
      case State::Tag:
        if (byte != '>') return;
        // The contents of <style> and <script> are not text: wait for their end tag.
        if (nameIs("style") || nameIs("script")) inCode = true;
        if (nameIs("/style") || nameIs("/scrip")) inCode = false;
        state = inCode ? State::Code : State::Text;
        return;
      case State::Code:
        if (byte == '<') startTag();
        return;
      case State::Entity:
        if (byte >= '0' && byte <= '9' && entity != Character::Name) {
          codepoint = codepoint * (entity == Character::Hex ? 16 : 10) + (byte - '0');
        } else if (entity == Character::Hex && (byte | 0x20) >= 'a' && (byte | 0x20) <= 'f') {
          codepoint = codepoint * 16 + ((byte | 0x20) - 'a' + 10);
        } else if (byte == '#') {
          entity = Character::Decimal;
        } else if ((byte | 0x20) == 'x' && entity == Character::Decimal) {
          entity = Character::Hex;
        } else if (byte == ';' || byte <= ' ') {
          if (entity != Character::Name) count(codepoint);
          state = State::Text;
        } else {
          entity = Character::Name;
        }
        return;
      case State::Text:
        break;
    }
    if (byte < 0x80) {
      pending = 0;
      if (byte == '<') startTag();
      if (byte == '&') {
        state = State::Entity;
        entity = Character::Name;
        codepoint = 0;
      }
      if ((byte | 0x20) >= 'a' && (byte | 0x20) <= 'z') ++letters;
    } else if (byte >= 0xC0) {
      pending = byte >= 0xF0 ? 3 : byte >= 0xE0 ? 2 : 1;
      codepoint = byte & (0x3F >> pending);
    } else if (pending > 0) {
      codepoint = codepoint << 6 | (byte & 0x3F);
      if (--pending == 0) count(codepoint);
    }
  }

  enum class Character : uint8_t { Name, Decimal, Hex };
  Character entity = Character::Name;  // how the &...; being read is written

  void startTag() {
    state = State::TagName;
    nameLength = 0;
  }
  bool nameIs(const std::string_view tag) const { return std::string_view(name, nameLength) == tag; }

  void count(const uint32_t cp) {
    // Common characters written differently in the two scripts.
    static constexpr char16_t SIMPLIFIED[] = u"这们说时国来个为会过对没还让见问动开经样";
    static constexpr char16_t TRADITIONAL[] = u"這們說時國來個為會過對沒還讓見問動開經樣";
    const auto among = [cp](const auto& set) {
      for (size_t i = 0; i + 1 < std::size(set); ++i) {
        if (set[i] == cp) return true;
      }
      return false;
    };
    if ((cp >= 0x3041 && cp <= 0x3096) || (cp >= 0x30A1 && cp <= 0x30FA)) {
      ++kana;
    } else if ((cp >= 0x3400 && cp <= 0x9FFF) || (cp >= 0x20000 && cp <= 0x3FFFD)) {
      ++han;
      simplified += among(SIMPLIFIED);
      traditional += among(TRADITIONAL);
    } else if (cp < 0xC0 || (cp >= 0x2000 && cp < 0x3041) || (cp >= 0xFE00 && cp <= 0xFFEF)) {
      return;  // punctuation, symbols, full-width forms
    }
    ++letters;
  }
};
