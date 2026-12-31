#!/bin/sh
# Builds engine.js + engine.wasm. Needs emscripten, and the firmware's main folder and LVGL:  MAIN=../../main LVGL=/path/to/lvgl sh build.sh
cd "$(dirname "$0")"; M=${MAIN:-src}; L=${LVGL:?}; C=${CONF:-$M}; mkdir -p o
INC="-I. -I$M -I$C -I$L -DLV_CONF_INCLUDE_SIMPLE -DAPP_COST -DHOOK=1000 -DLUAI_MAXCCALLS=100"
for f in $M/lua/*.c $M/fonts/fs_*.c $M/fonts/icon_24.c $L/src/font/lv_font.c $L/src/font/fmt_txt/lv_font_fmt_txt.c $M/apps/draw.c $M/apps/engine.c $M/apps/pack.c $M/apps/sound.c gamesnd.c wasm.c; do
  o=o/$(basename $f).o; [ $o -nt $f ] || emcc -O2 -w $INC -c $f -o $o || exit 1; done
emcc -O2 o/*.o -o ../core/engine.js -s MODULARIZE=1 -s EXPORT_NAME=HandsEngine -s ALLOW_MEMORY_GROWTH=1 -s INITIAL_MEMORY=33554432 -s TOTAL_STACK=1048576 -s ERROR_ON_UNDEFINED_SYMBOLS=0 -s ENVIRONMENT=web,worker -s EXPORT_ES6=1 -s USE_ES6_IMPORT_META=0 -s EXPORTED_RUNTIME_METHODS=UTF8ToString -s FILESYSTEM=0 -s SINGLE_FILE=1 -Wno-undefined
ls -la ../core/engine.js
