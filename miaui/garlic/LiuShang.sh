#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
set -eu
cd "$(dirname "$0")/LiuShang"
[ -x ./liushang ] || chmod +x ./liushang
exec ./liushang >log.txt 2>&1
