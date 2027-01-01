#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
# Run from the repository root after make sim.
set -eu
d=upstream/src
flags=(-std=gnu11 -O3 -ffp-contract=off -fno-strict-aliasing -DSIZHU_RELEASE -DFELUCCA_CPU2=0
    -I.build -I"$d/tests" -I"$d/build/gen" -I"$d/firmware/src" -I"$d/firmware/hal"
    -I"$d/firmware/bsp/chip" -I"$d/firmware/bsp/boards/fm1")
python3 miaui/font.py > .build/strip.h
if [[ ${1:-} == desktop ]]; then
    cc "${flags[@]}" miaui/main.c -o .build/liushang ${HOST_FLAGS:-$(pkg-config --cflags --libs sdl2)} -lm
    exit
fi
cross="${SDK:-$PWD/.build/sdk}/bin/arm-buildroot-linux-gnueabihf-"
flags+=(-DMIAUI_DEVICE -marm -mcpu=cortex-a9 -mfpu=neon-fp16 -mfloat-abi=hard)
"${cross}gcc" "${flags[@]}" miaui/main.c -o .build/liushang-arm -lSDL2 -lm
"${cross}gcc" "${flags[@]}" -DMIAUI_TEST miaui/main.c -o .build/miaui-test -lSDL2 -lm
mkdir -p .build/miaui-test-data
(cd .build/miaui-test-data && SDL_AUDIODRIVER=dummy qemu-arm -cpu cortex-a9 \
    -L "$("${cross}gcc" -print-sysroot)" ../miaui-test)
pak=.build/miaui/Ports/LiuShang.pak
mkdir -p "$pak" dist
"${cross}strip" -o "$pak/liushang" .build/liushang-arm
cp miaui/launch.sh miaui/README.md "$pak/"
cat LICENSE "$d/LICENSE" "$d/LICENSES/MPL-2.0.txt" > "$pak/LICENSE"
chmod 755 "$pak/launch.sh" "$pak/liushang"
(cd .build/miaui && zip -q -FS ../../dist/LiuShang-MiaUI.zip Ports/LiuShang.pak/{launch.sh,liushang,README.md,LICENSE})
for lang in '' -en; do
    python3 -c "from PIL import Image; Image.open('.build/miaui-test-data/listen$lang.bmp').save('dist/LiuShang-MiaUI$lang.png')"
done
