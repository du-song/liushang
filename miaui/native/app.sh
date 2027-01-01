#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
cd "$(dirname "$0")/LiuShang"
if [ -f liushang.armhf ]; then
    # Stock OS may have a 64-bit kernel and 32-bit userspace.
    export LIUSHANG_PAD=h700
    case "$(getconf LONG_BIT 2>/dev/null || true)" in
        32) player=liushang.armhf ;;
        64) player=liushang.aarch64 ;;
        *) if [ -e /lib/ld-linux-aarch64.so.1 ]; then player=liushang.aarch64
           else player=liushang.armhf; fi ;;
    esac
else
    # GarlicOS 2.x boots armhf on H700 and sets up its own fbcon driver.
    player=liushang
fi
[ -x "$player" ] || chmod +x "$player"
exec "./$player"
