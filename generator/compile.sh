#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
d=${FM1:-../upstream}/src
export ZIG_GLOBAL_CACHE_DIR="$PWD/cache"
sed -e '/sys\/wait.h/d' -e '/^#define inst /,/^static void host_tracks_init/{ /^static void host_tracks_init/!d; }' -e '/^\/\* A saved SAMPLE PERC/,$d' "$d/tests/hostsim.c" > sim.h
"${ZIG:-zig}" cc -target wasm32-wasi -mexec-model=reactor -O3 -ffp-contract=off -std=gnu99 -w -DSIZHU_RELEASE -DFELUCCA_CPU2=0 -I../.build -I"$d/tests" -I"$d/build/gen" -I"$d/firmware/src" -I"$d/firmware/hal" -I"$d/firmware/bsp/chip" -I"$d/firmware/bsp/boards/fm1" -Wl,-z,stack-size=1048576 -Wl,--strip-all -Wl,--export-dynamic -o sz.wasm engine.c
