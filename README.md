# CrossPoint Vertical (unofficial)

Read Chinese and Japanese books in vertical text (直排 / 縦書き) on the **Xteink X4 Classic** e-reader.

**Works on:** Xteink X4 Classic, the only device it has been tested on. It may build for other CrossPoint devices, but that is untested.

**Main features:**

- **Vertical text** for Chinese and Japanese EPUBs, in columns from right to left, with ruby
- **Text and screen direction for each language**, or for a single book
- **Landscape by default** for English and other alphabets, for longer lines
- **A fuller font** with 45,548 characters, including ①, ㄅㄆㄇ, Korean and emoji
- **Plain white or black sleep screens**, and recovery when the SD card is taken out

This is a personal, unofficial project based on [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) 2.1.0, which is the work of the [CrossPoint Reader organization and its contributors](https://github.com/crosspoint-reader/crosspoint-reader/graphs/contributors). It is not affiliated with or endorsed by them. Please report problems with this version here, not to CrossPoint.

![Chinese and Japanese in vertical text](./docs/images/vertical-text.png)

## Contents

- [All features](#all-features)
- [A fuller font: NotoSansCJKPlus](#a-fuller-font-notosanscjkplus)
- [Before you install](#before-you-install)
- [Build it](#build-it)
- [Credits and license](#credits-and-license)

## All features

- Vertical text for Japanese and Chinese EPUBs, with ruby, upright short numbers, vertical punctuation, images, links, clippings and dictionary lookup.
- Text direction by book, by language (Japanese, Chinese, other), or for one book only.
- A separate screen direction for each language and text direction. Books in alphabets open in landscape by default, for longer lines.
- Column gap setting for vertical Chinese.
- Language detection for books with a wrong or missing language tag.
- Plain white and plain black sleep screens.
- If the SD card is taken out while the reader is on, it asks for the card and restarts when the card is back.
- Reader menus open upright over a landscape page.

See the [User Guide](./USER_GUIDE.md) for the settings.

## A fuller font: NotoSansCJKPlus

Made for this project: 45,548 characters, against 23,942 in the NotoSansCJKJP font it started from. It adds circled numbers (①), bopomofo (ㄅㄆㄇ), Korean, emoji and about 6,600 rarer Chinese characters, which otherwise show as �. It should also work with the official CrossPoint.

![The same page before and after](./docs/images/cjk-plus.png)

**[Get the font and read more](https://github.com/Sam5566/crosspoint-vertical/tree/font)**

## Before you install

- Tested on one device only: an Xteink X4 Classic. Other devices are untested. Use it at your own risk, and back up your reader first.
- **Check for Updates** installs the official CrossPoint, which removes vertical text. The reader warns you first.
- That warning also says an update overwrites the original Xteink system. This is true when the original system is still in the reader's second firmware slot; otherwise it overwrites whatever is there.
- Chinese and Japanese need a font with those characters on the SD card, such as [NotoSansCJKPlus](https://github.com/Sam5566/crosspoint-vertical/tree/font).
- There are no ready-made downloads here; you need to build it yourself.

## Build it

You need Python 3.8 or newer and [pioarduino PlatformIO Core](https://github.com/pioarduino/platformio-core).

```bash
git clone --recursive https://github.com/Sam5566/crosspoint-vertical
cd crosspoint-vertical
pio run -e x4c-gh_release
```

This builds the firmware for the X4 Classic, in `.pio/build/x4c-gh_release/firmware.bin`. For everything else, such as other devices and how to install firmware, see the [official CrossPoint README](https://github.com/crosspoint-reader/crosspoint-reader#readme). Its web installer and releases are for the official CrossPoint, without vertical text.

The other documents in this repository, such as the User Guide and the contributing guides, were written by the CrossPoint project, with small additions for this version.

## Credits and license

- [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), MIT, Copyright (c) 2025 CrossPoint Reader organization. Almost all of the code here is theirs, and its full history is kept.
- Earlier vertical-text versions studied for this work, all MIT: [crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp) (Copyright (c) 2025 Dave Allie, aBER), whose list of characters that cannot start a line is used here; [Matcha Reader](https://github.com/eszter007/matcha-reader) (Copyright (c) 2025 CrossPoint Reader organization, 2026 Eszter Schuffert), for selecting words in vertical text; and [CrossMosa](https://github.com/anki630/crossmosa) (Copyright (c) 2025 Dave Allie).
- The changes were written with the help of Claude (Anthropic).
- The code is under the [MIT License](./LICENSE). Third-party parts keep their own licenses, and the built firmware is under GPLv3 because it includes wolfSSL, as explained in that file.
