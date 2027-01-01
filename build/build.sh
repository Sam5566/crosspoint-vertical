#!/bin/sh
# Builds NotoSansCJKPlus. Usage: build.sh PATH_TO_CROSSPOINT_READER
# Needs Python with freetype-py and fonttools, and these files next to this script:
#   NotoSansCJKjp-Regular.otf, NotoSansCJKjp-Bold.otf  (github.com/notofonts/noto-cjk, Sans/OTF/Japanese)
#   Sans.ttf, Symbols.ttf, Symbols2.ttf, Math.ttf      (Noto Sans, Symbols, Symbols 2, Math; notofonts.github.io)
#   Emoji.ttf                                          (Noto Emoji)
C=$(cd "$1" && pwd) || exit 1
cd "$(dirname "$0")" || exit 1
python3 extra.py || exit 1
I='cjk,latin-ext,punctuation,reading,symbols,hangul,(0x0250-0x02AF),(0x1F00-0x1FFF),(0x3100-0x312F),(0x31A0-0x31BF),(0x3200-0x32FF),(0x3400-0x4DBF),(0xFE30-0xFE6B),(0x2300-0x23FF),(0x2580-0x259F),(0x2B00-0x2BFF),(0x1F300-0x1F64F),(0x25772-0x25772),(0x2BAC7-0x2BAC7)'
for s in 8 10 12 14 16 18; do
  python3 "$C/lib/EpdFont/scripts/fontconvert_sdcard.py" --intervals "$I" --sizes $s \
    --regular NotoSansCJKjp-Regular.otf --bold NotoSansCJKjp-Bold.otf \
    --fallback-regular Extra.ttf --fallback-bold Extra.ttf \
    --name NotoSansCJKPlus --output-dir ../NotoSansCJKPlus
done
