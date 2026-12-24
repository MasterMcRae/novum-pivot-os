#!/usr/bin/env bash
# Build the host simulator. Usage: ./sim/build.sh [path-to-lvgl]
set -e
cd "$(dirname "$0")/.."
LVGL=${1:-${LVGL_PATH:-third_party/lvgl}}
[ -f "$LVGL/lvgl.h" ] || { echo "LVGL not found at $LVGL (clone v9.2.2 there)"; exit 1; }

OUT=sim/out
mkdir -p "$OUT" "$OUT/obj"
CC=${CC:-gcc}
LUA=${LUA:-third_party/lua}
[ -f "$LUA/lua.h" ] || { echo "Lua not found at $LUA"; exit 1; }

CFLAGS="-O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-unused-variable -Wno-unused-function -DLV_CONF_INCLUDE_SIMPLE -I sim -I ui -I ui/core -I $LVGL -I $LUA"

SRC="$(find "$LVGL/src" -name '*.c') $(ls ui/*.c ui/apps/*.c ui/core/*.c ui/fonts/*.c) $(ls $LUA/*.c) sim/main.c"
objs=()
for f in $SRC; do
  o="$OUT/obj/$(echo "$f" | tr "/." "__").o"
  objs+=("$o")
  [ -f "$o" ] && [ "$o" -nt "$f" ] && continue
  $CC $CFLAGS -c "$f" -o "$o" &
  while [ "$(jobs -r | wc -l)" -ge "$(nproc)" ]; do wait -n; done
done
wait
$CC "${objs[@]}" -o "$OUT/np_sim" -lm
echo "built $OUT/np_sim"
