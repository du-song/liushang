#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
set -eu
sdk=${SDK:-$PWD/.build/sdk}
if test -x "$sdk/bin/arm-buildroot-linux-gnueabihf-gcc"; then exit; fi
mkdir -p .build
url=https://github.com/rg35xx-cfw/rg35xx-cfw.github.io/releases/download/rg35xx_batocera_sdk_alpha_0.5
curl -fsSL --retry 3 "$url/arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz" -o .build/sdk.tar.gz
echo '75be8dba2a1063166e2754bdf77d43f343944ad203def5e5fdc1efd6cf2be902  .build/sdk.tar.gz' | sha256sum -c -
mkdir "$sdk"
tar -xzf .build/sdk.tar.gz --strip-components=1 -C "$sdk"
"$sdk/relocate-sdk.sh"
