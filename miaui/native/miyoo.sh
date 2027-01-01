#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
cd "$(dirname "$0")"
export LD_LIBRARY_PATH="/mnt/SDCARD/miyoo/lib:${LD_LIBRARY_PATH:-}"
[ -x liushang ] || chmod +x liushang
exec ./liushang
