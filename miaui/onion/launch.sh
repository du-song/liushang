#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
cd "$(dirname "$0")"
player="$PWD/liushang"
[ -x "$player" ] || chmod +x "$player"
export LD_LIBRARY_PATH="/mnt/SDCARD/miyoo/lib:${LD_LIBRARY_PATH:-}"
profile=/mnt/SDCARD/Saves/CurrentProfile/saves/LiuShang
mkdir -p "$profile"
cd "$profile"
exec "$player"
