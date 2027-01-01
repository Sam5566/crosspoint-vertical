# NotoSansCJKPlus

A fuller Chinese, Japanese and Korean font for [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) and CrossPoint Vertical. It fills the gaps that show up as � in real books.

![The same page with NotoSansCJKJP (left) and NotoSansCJKPlus (right)](images/before-after.png)

*The same page with the NotoSansCJKJP font (left) and with NotoSansCJKPlus (right).*

## What it adds

| Characters | NotoSansCJKJP | NotoSansCJKPlus |
|---|---|---|
| All | 23,942 | **45,548** |
| Chinese characters (common and rarer) | 20,976 | **27,561** |
| Korean syllables | 0 | **11,172** |
| Circled and other numbers, such as ① ⑳ ⒈ | 0 | **160** |
| Bopomofo (注音), such as ㄅ ㄏ ㄨ | 0 | **43** |
| Emoji, in black and white | 0 | **848** |
| Arrows and maths | 99 | **368** |

- In a test library of 759 books, books with missing characters fell from 287 to 29.
- Every character of NotoSansCJKJP is still here.
- Regular and bold, in sizes 8, 10, 12, 14, 16 and 18.
- Not included: Thai, Arabic, Hebrew, and the newest emoji. Shared characters use the Japanese shapes.

## Install

1. Copy the `NotoSansCJKPlus` folder into `/fonts/` on the SD card. It needs about 100 MB. You can leave out sizes you don't use.
2. On the reader, choose **NotoSansCJKPlus** as the reader font.

Each chapter is laid out again the first time you open it.

It uses CrossPoint's `.cpfont` format and was tested on an Xteink X4 Classic.

## Credits and license

Made from Google and Adobe's [Noto fonts](https://github.com/notofonts): Noto Sans CJK JP, Noto Sans, Noto Sans Symbols, Noto Sans Symbols 2, Noto Sans Math and Noto Emoji. Converted with CrossPoint's font tool; the script is in [build](build/).

Under the [SIL Open Font License 1.1](LICENSE). You may use, share and change it, but not sell it by itself. It is not made or endorsed by Google or Adobe.
