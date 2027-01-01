#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
# Use the firmware's PortMaster controller database and display setup.
here=$(cd "$(dirname "$0")" && pwd) || exit 1
XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
for controlfolder in "${HM_TOOLS_DIR:-/opt/system/Tools}/PortMaster" /opt/system/Tools/PortMaster /opt/tools/PortMaster /roms/tools/PortMaster /roms2/tools/PortMaster \
    "$XDG_DATA_HOME/PortMaster" /roms/ports/PortMaster /mnt/mmc/MUOS/PortMaster \
    /mnt/SDCARD/Apps/PortMaster/PortMaster /var/data/PortMaster /userdata/roms/ports/PortMaster \
    /mnt/SDCARD/Persistent/portmaster/PortMaster "${EMU_DIR:-/PortMaster}" /PortMaster "$here/PortMaster"; do
    [ -f "$controlfolder/control.txt" ] && break
done
if [ ! -f "$controlfolder/control.txt" ]; then echo 'Install PortMaster first' >&2; exit 1; fi
source "$controlfolder/control.txt"
[ -f "$controlfolder/mod_${CFW_NAME}.txt" ] && source "$controlfolder/mod_${CFW_NAME}.txt"
get_controls
GAMEDIR="${HM_PORTS_DIR:-/$directory/ports}/liushang"
[ -d "$GAMEDIR" ] || GAMEDIR="$here/liushang"
cd "$GAMEDIR" || exit 1
case "${DEVICE_ARCH:-$(uname -m)}" in
    aarch64|arm64) arch=aarch64 ;;
    armhf|armv7*|armv8l) arch=armhf ;;
    x86_64|amd64) arch=x86_64 ;;
    *) echo 'Unsupported CPU' >&2; exit 1 ;;
esac
GAME="$PWD/liushang.$arch"
[ -x "$GAME" ] || chmod +x "$GAME" || exit 1
[ -n "$sdl_controllerconfig" ] && export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
mkdir -p conf && cd conf || exit 1
type pm_platform_helper >/dev/null 2>&1 && pm_platform_helper "$GAME"
"$GAME" > ../log.txt 2>&1
result=$?
type pm_finish >/dev/null 2>&1 && pm_finish
exit "$result"
