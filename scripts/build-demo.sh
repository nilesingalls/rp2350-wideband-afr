#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/.." && pwd)"
vendor="$(realpath "${1:?Usage: bash scripts/build-demo.sh /path/to/RP2350-Touch-LCD-2.1}")"
: "${PICO_SDK_PATH:?Set PICO_SDK_PATH to Pico SDK 2.2.0}"
cp "$repo/firmware/src/lvgl_example_classic.c" "$vendor/examples/lvgl/lvgl_example/lvgl_example.c"
cp "$repo"/firmware/src/badge_*.h "$vendor/examples/lvgl/lvgl_example/"
bash "$repo/scripts/generate-badge-frames.sh" "$vendor/examples/lvgl/lvgl_example/badge_frames.h"
sed -i -E 's/^#define LV_FONT_MONTSERRAT_48 +0/#define LV_FONT_MONTSERRAT_48 1/' "$vendor/libraries/lvgl/lv_conf.h"
cmake -S "$vendor" -B "$vendor/build-afr-classic" -G Ninja -DPICO_FLASH_SIZE_BYTES=16777216
cmake --build "$vendor/build-afr-classic" --target lvgl_example -j4
mkdir -p "$repo/dist"
cp "$vendor/build-afr-classic/examples/lvgl/lvgl_example/lvgl_example.uf2" "$repo/dist/rp2350-wideband-afr-v0.2.4-del-sol-classic.uf2"
