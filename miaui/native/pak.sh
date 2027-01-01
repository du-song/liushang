#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
cd "$(dirname "$0")"
case "$PWD" in
    */h700/*|*/rg35xxplus/*) export LIUSHANG_PAD=h700 ;;
    */tg5040/*|*/tg5050/*) export LIUSHANG_PAD=trimui ;;
    */miyoomini/*) export LD_LIBRARY_PATH="${LD_LIBRARY_PATH:-}:/mnt/SDCARD/miyoo/lib" ;;
    *) exit 1 ;;
esac
player="$PWD/liushang"
[ -x "$player" ] || chmod +x "$player"
profile="${USERDATA_PATH:-$PWD}/LiuShang"
mkdir -p "$profile"
cd "$profile"
exec "$player"
