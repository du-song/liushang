#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
# Compile against pinned target ABI files. The handheld OS supplies SDL.
set -eu
root="$PWD/.build/handheld-sdk"
mkdir -p "$root"
fetch(){
    local file="$root/${1##*/}"
    if ! test -s "$file"; then curl -fsSL --retry 3 "$1" -o "$file"; fi
    echo "$2  $file" | sha256sum -c -
    if [[ "$file" == *.deb ]]; then dpkg-deb -x "$file" "$root"; fi
}
base=https://deb.debian.org/debian/pool/main/libs
fetch "$base/libsdl2/libsdl2-dev_2.0.14+dfsg2-3+deb11u1_arm64.deb" 77c694ed46f03290c61349261b03bf3765ec626454fcde22185326e939344845
fetch "$base/libsdl2/libsdl2-2.0-0_2.0.14+dfsg2-3+deb11u1_arm64.deb" 8a8b0ef43a4d7825a23ea817e7dd656dde7fe3fe58e87d20c7fdfd4fc72f373c
fetch "$base/libsdl2/libsdl2-dev_2.0.14+dfsg2-3+deb11u1_armhf.deb" b0de6cb91517a848451f4dab5ab2c6515c810f9c1fc46a4ee0f31e4dd9099bf1
fetch "$base/libsdl2/libsdl2-2.0-0_2.0.14+dfsg2-3+deb11u1_armhf.deb" b5d2ca16b9d4e861993f99e6722c19767bbe360448bffb69a769b6a570142e01
fetch "$base/libsdl2/libsdl2-dev_2.0.14+dfsg2-3+deb11u1_amd64.deb" 509625ecf274d1d9c8209c48c297755d7baf199f5f8d42559035a7c185224908
fetch "$base/libsdl2/libsdl2-2.0-0_2.0.14+dfsg2-3+deb11u1_amd64.deb" 120802f47d693cd3c8935386c3a58b2cd57acc231b22656213710e7ba134ff35
fetch "$base/libsdl1.2/libsdl1.2-dev_1.2.15+dfsg2-8_armhf.deb" 6b43cb41454ac4609b6724fb3701eb0ce64b3b851dc32d44b6e54e981cf37746
fetch https://raw.githubusercontent.com/OnionUI/Onion/07505ea58c7bba698d6b9220ff43946a43cac76b/static/build/miyoo/lib/libSDL-1.2.so.0.11.4 0f1ddcb8389c858feee20bca2fdc45551368ce3a57d09eeeaaa2574acdea908b
export ZIG_GLOBAL_CACHE_DIR="$PWD/generator/cache"
d=upstream/src
flags=(-std=gnu11 -O3 -ffp-contract=off -fno-strict-aliasing -DSIZHU_RELEASE -DFELUCCA_CPU2=0
    -I.build -I"$d/tests" -I"$d/build/gen" -I"$d/firmware/src" -I"$d/firmware/hal"
    -I"$d/firmware/bsp/chip" -I"$d/firmware/bsp/boards/fm1" -I"$root/usr/include" -s)
python3 miaui/font.py > .build/strip.h
variant(){
    local name=$1 arch=$2 abi=$3 libc=$4
    local options=(-I"$root/usr/include/$abi")
    local lib="$root/usr/lib/$abi/libSDL2.so"
    local runner=()
    case $arch in
        arm) options+=(-mcpu=cortex_a9); runner=(qemu-arm -cpu cortex-a9) ;;
        aarch64) runner=(qemu-aarch64) ;;
    esac
    if [[ $name == onion || $name == garlic2 ]]; then
        options+=("-D${name^^}")
        lib="$root/libSDL-1.2.so.0.11.4"
    else
        options+=(-DPORTMASTER)
    fi
    local target="$abi.$libc"
    local test_target="${abi/gnu/musl}"
    "${ZIG:-zig}" cc -target "$target" "${flags[@]}" "${options[@]}" miaui/main.c "$lib" -o ".build/liushang.$name" -lm
    # Exercise the same synthesizer and controls with a static test harness.
    "${ZIG:-zig}" cc -target "$test_target" "${flags[@]}" "${options[@]}" -DVARIANT_TEST -UNDEBUG \
        miaui/main.c -static -o ".build/check-$name" -lm
    "${runner[@]}" ".build/check-$name"
    file ".build/liushang.$name"
}
variant aarch64 aarch64 aarch64-linux-gnu 2.17
variant armhf arm arm-linux-gnueabihf 2.19
variant x86_64 x86_64 x86_64-linux-gnu 2.17
variant onion arm arm-linux-gnueabihf 2.19
variant garlic2 arm arm-linux-gnueabihf 2.19

# GarlicOS runs its own uClibc userspace. Use only the kernel ABI.
garlic=(-target arm-linux-musleabihf -mcpu=cortex_a9 -static -DGARLIC)
"${ZIG:-zig}" cc "${flags[@]}" "${garlic[@]}" miaui/main.c -o .build/liushang.garlic -lm
"${ZIG:-zig}" cc "${flags[@]}" "${garlic[@]}" -DVARIANT_TEST -UNDEBUG miaui/main.c -o .build/check-garlic -lm
qemu-arm -cpu cortex-a9 .build/check-garlic
