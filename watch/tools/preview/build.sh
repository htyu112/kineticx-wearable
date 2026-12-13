#!/bin/sh
# Renders the watch screens to images. Needs the PlatformIO libs downloaded
# (run `pio pkg install` in firmware/watch first). Usage: ./build.sh <out dir>
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
WATCH="$HERE/../.."
LVGL="$WATCH/.pio/libdeps/t-display-s3/lvgl"
OUT=${1:-"$HERE/out"}
mkdir -p "$OUT/obj"
FLAGS="-O1 -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I$HERE/stub -I$WATCH/include -I$LVGL -I$WATCH/src"
for c in $(find "$LVGL/src" -name '*.c'); do
  o="$OUT/obj/$(echo "$c" | sed "s#$LVGL/##; s#/#_#g").o"
  [ -f "$o" ] || cc $FLAGS -w -c "$c" -o "$o"
done
c++ -std=c++17 $FLAGS -c "$WATCH/src/ui.cpp" -o "$OUT/obj/ui.o"
c++ -std=c++17 $FLAGS -c "$HERE/preview.cpp" -o "$OUT/obj/preview.o"
c++ "$OUT"/obj/*.o -o "$OUT/preview"
"$OUT/preview" "$OUT"
for b in "$OUT"/*.bmp; do sips -s format png "$b" --out "${b%.bmp}.png" >/dev/null; done
