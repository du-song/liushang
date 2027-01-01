#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
cd "$(dirname "$0")/.."
d=upstream/src
export ZIG_GLOBAL_CACHE_DIR="$PWD/generator/cache"
mkdir -p .build
node tools/score.cjs
python3 tools/font.py
"${ZIG:-zig}" cc -target wasm32-wasi -mexec-model=reactor -O3 -ffp-contract=off -std=gnu99 -w -DSIZHU_RELEASE -DFELUCCA_CPU2=0 -I"$d/tests" -I"$d/build/gen" -I"$d/firmware/src" -I"$d/firmware/hal" -I"$d/firmware/bsp/chip" -I"$d/firmware/bsp/boards/fm1" -I.build -Wl,-z,stack-size=1048576 -Wl,--strip-all -Wl,--export-dynamic -o .build/panel.wasm sim/entry.c
