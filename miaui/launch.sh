#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
set -eu
cd "$(dirname "$0")"
player="$PWD/liushang"
[ -x "$player" ] || chmod +x "$player"
if [ -n "${CPU_SPEED_GAME:-}" ] && command -v overclock.elf >/dev/null; then
    overclock.elf "$CPU_SPEED_GAME"
fi
profile="${USERDATA_PATH:-/userdata/Profile}/LiuShang"
mkdir -p "$profile"
cd "$profile"
exec "$player"
