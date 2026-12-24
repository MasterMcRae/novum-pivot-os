#!/usr/bin/env bash
# Regenerate the CJK font subsets from every Chinese character that appears in
# the UI sources. Run after adding or editing any Chinese string:
#   ./tools/gen_fonts.sh [/path/to/NotoSansSC.otf]
# Requires: lv_font_conv (npm i -g lv_font_conv), fonttools (for .ttc sources).
set -e
cd "$(dirname "$0")/.."
SRC_FONT=${1:-/tmp/NotoSansSC-Regular.otf}
[ -f "$SRC_FONT" ] || { echo "missing $SRC_FONT (extract the SC face from NotoSansCJK-Regular.ttc)"; exit 1; }

CHARS=$(python3 - <<'PY'
import glob
seen = []
files = (glob.glob('ui/**/*.c', recursive=True) + glob.glob('ui/*.h')
         + glob.glob('samples/pva/**/*.lua', recursive=True)
         + glob.glob('docs/**/*.md', recursive=True))
for f in files:
    for ch in open(f, encoding='utf-8').read():
        if ord(ch) > 0x2000 and ch not in seen:
            seen.append(ch)
# characters the date/calendar formatter assembles at runtime
for ch in "年月日周一二三四五六星期":
    if ch not in seen:
        seen.append(ch)
print(''.join(sorted(seen)))
PY
)
echo "glyphs: $(echo -n "$CHARS" | wc -m)"

mkdir -p ui/fonts
for S in 12 14 16 20 24 28; do
  lv_font_conv --font "$SRC_FONT" \
      --range 0x20-0x7e --range 0xa0-0xff --symbols "$CHARS" \
      --size $S --bpp 4 --format lvgl --no-compress --lv-include lvgl.h \
      -o "ui/fonts/np_font_$S.c"
done
du -ch ui/fonts/*.c | tail -1
