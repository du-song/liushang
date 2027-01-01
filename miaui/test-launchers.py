# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Run packaged launchers from outside the game directory using stub binaries."""
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

def run(name, launch, binary, profile, pad='', bits=64, tools=None):
    with TemporaryDirectory(prefix='SD card ') as tmp:
        root = Path(tmp)
        with ZipFile('dist/'+name+'.zip') as archive:
            archive.extractall(root)
            assert archive.getinfo(launch).external_attr >> 16 & 0o111
            assert archive.getinfo(binary).external_attr >> 16 & 0o111
        env = dict(os.environ, PATH=tmp+':/usr/bin:/bin', USERDATA_PATH=tmp+'/userdata',
                   LIUSHANG_PAD='', DEVICE_ARCH='aarch64', HM_PORTS_DIR=tmp)
        (root/'getconf').write_text(f'#!/bin/sh\necho {bits}\n')
        (root/'getconf').chmod(0o755)
        if tools:
            env['HM_TOOLS_DIR'] = tmp+'/system tools'
            pm = Path(env['HM_TOOLS_DIR'])/'PortMaster'
            pm.mkdir(parents=True)
            (pm/'control.txt').write_text('get_controls(){ export LIUSHANG_PAD=mock; }\n')
        # Zip extraction leaves executables without +x, as on some cards.
        (root/binary).write_text('#!/bin/sh\nprintf "%s" "$LIUSHANG_PAD" > result\n')
        subprocess.run(['bash' if tools else 'sh', root/launch], env=env, check=True)
        assert (root/profile/'result').read_text() == pad

for bits, arch in [(64, 'aarch64'), (32, 'armhf')]:
    run('LiuShang-Stock', 'Roms/APPS/LiuShang.sh', 'Roms/APPS/LiuShang/liushang.'+arch,
        'Roms/APPS/LiuShang', 'h700', bits)
run('LiuShang-Garlic2','Library/Apps/LiuShang.sh','Library/Apps/LiuShang/liushang','Library/Apps/LiuShang')
run('LiuShang-Miyoo','App/LiuShang/launch.sh','App/LiuShang/liushang','App/LiuShang')
for platform, pad in [('rg35xxplus','h700'), ('h700','h700'), ('tg5040','trimui'),
                      ('tg5050','trimui'), ('miyoomini','')]:
    path = f'Tools/{platform}/LiuShang.pak/'
    run('LiuShang-MinUI', path+'launch.sh', path+'liushang', 'userdata/LiuShang', pad)
run('liushang','LiuShang.sh','liushang/liushang.aarch64','liushang/conf','mock',tools=True)
print('Handheld paths, native controls, profile locations and PortMaster discovery OK')
