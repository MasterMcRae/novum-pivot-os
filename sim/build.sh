#!/usr/bin/env bash
# Build the host simulator. Usage: ./sim/build.sh [path-to-lvgl]
set -e
cd "$(dirname "$0")/.."
LVGL=${1:-${LVGL_PATH:-third_party/lvgl}}
[ -f "$LVGL/lvgl.h" ] || { echo "LVGL not found at $LVGL (clone v9.2.2 there)"; exit 1; }

OUT=sim/out
mkdir -p "$OUT" "$OUT/obj"
CC=${CC:-gcc}
CFLAGS="-O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -DLV_CONF_INCLUDE_SIMPLE -I sim -I ui -I ui/core -I $LVGL"

SRC="$(find "$LVGL/src" -name '*.c') $(ls ui/*.c ui/apps/*.c ui/core/*.c) sim/main.c"
objs=()
i=0
for f in $SRC; do
  o="$OUT/obj/$i.o"; i=$((i+1))
  objs+=("$o")
  [ -f "$o" ] && [ "$o" -nt "$f" ] && continue
  $CC $CFLAGS -c "$f" -o "$o" &
  while [ "$(jobs -r | wc -l)" -ge "$(nproc)" ]; do wait -n; done
done
wait
$CC "${objs[@]}" -o "$OUT/np_sim" -lm
echo "built $OUT/np_sim"
