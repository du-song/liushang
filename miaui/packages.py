# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Create the additional offline archives with explicit file lists and permissions."""
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import json
import subprocess
from PIL import Image, ImageDraw, ImageFont

def package(name, contents):
    with ZipFile('dist/'+name, 'w') as archive:
        for target, (source, mode, machine) in contents.items():
            data = Path(source).read_bytes()
            if machine:
                assert data[:4] == b'\x7fELF' and int.from_bytes(data[18:20], 'little') == machine
                deps = subprocess.check_output(['readelf', '-d', source], text=True)
                if source == '.build/liushang.garlic':
                    assert 'NEEDED' not in deps
                else:
                    library = 'libSDL-1.2.so.0' if source.endswith(('.onion', '.garlic2')) else 'libSDL2-2.0.so.0'
                    assert library in deps
            elif target.endswith('.json'):
                json.loads(data)
            elif target.endswith('.sh'):
                subprocess.run(['bash', '-n', source], check=True)
            info = ZipInfo(target)
            info.external_attr = (0o100000 | mode) << 16
            archive.writestr(info, data, compress_type=ZIP_DEFLATED)
    with ZipFile('dist/'+name) as archive:
        assert archive.testzip() is None
        print(name, archive.namelist())

def docs(directory):
    return {directory+'LICENSE': ('.build/miaui/Ports/LiuShang.pak/LICENSE', 0o644, 0),
            directory+'README.md': ('miaui/README.md', 0o644, 0)}

package('liushang.zip', {
    'LiuShang.sh': ('miaui/portmaster/LiuShang.sh', 0o755, 0),
    'liushang/port.json': ('miaui/portmaster/port.json', 0o644, 0),
    'liushang/gameinfo.xml': ('miaui/portmaster/gameinfo.xml', 0o644, 0),
    'liushang/screenshot.png': ('dist/LiuShang-MiaUI-en.png', 0o644, 0),
    **{'liushang/liushang.'+arch: ('.build/liushang.'+arch, 0o755, machine)
       for arch, machine in [('armhf',40),('aarch64',183),('x86_64',62)]},
    **docs('liushang/')
})
package('LiuShang-Onion.zip', {
    'App/LiuShang/config.json': ('miaui/onion/config.json', 0o644, 0),
    'App/LiuShang/launch.sh': ('miaui/onion/launch.sh', 0o755, 0),
    'App/LiuShang/liushang': ('.build/liushang.onion', 0o755, 40),
    **docs('App/LiuShang/')
})

package('LiuShang-Garlic.zip', {
    'ROMS/PORTS/LiuShang.sh': ('miaui/garlic/LiuShang.sh', 0o755, 0),
    'ROMS/PORTS/LiuShang/liushang': ('.build/liushang.garlic', 0o755, 40),
    **docs('ROMS/PORTS/LiuShang/')
})

# The stock Miyoo launcher loads the icon relative to config.json.
icon = Image.new('RGBA', (64, 64))
draw = ImageDraw.Draw(icon)
draw.rounded_rectangle((2, 2, 61, 61), 12, fill='#204844')
draw.text((32, 30), '觞', font=ImageFont.truetype('NotoSansCJK-Bold.ttc', 43, index=2),
          anchor='mm', fill='#f5e6c0')
icon.save('.build/miyoo-icon.png')
package('LiuShang-Miyoo.zip', {
    'App/LiuShang/config.json': ('miaui/native/config.json', 0o644, 0),
    'App/LiuShang/icon.png': ('.build/miyoo-icon.png', 0o644, 0),
    'App/LiuShang/launch.sh': ('miaui/native/miyoo.sh', 0o755, 0),
    'App/LiuShang/liushang': ('.build/liushang.onion', 0o755, 40),
    **docs('App/LiuShang/')
})

package('LiuShang-Stock.zip', {
    'Roms/APPS/LiuShang.sh': ('miaui/native/app.sh', 0o755, 0),
    'Roms/APPS/LiuShang/liushang.aarch64': ('.build/liushang.aarch64', 0o755, 183),
    'Roms/APPS/LiuShang/liushang.armhf': ('.build/liushang.armhf', 0o755, 40),
    **docs('Roms/APPS/LiuShang/')
})

package('LiuShang-Garlic2.zip', {
    'Library/Apps/LiuShang.sh': ('miaui/native/app.sh', 0o755, 0),
    'Library/Apps/LiuShang/liushang': ('.build/liushang.garlic2', 0o755, 40),
    **docs('Library/Apps/LiuShang/')
})

# MinUI's rg35xxplus toolchain uses armhf. NextUI uses the h700 folder.
paks = {}
for platform, binary, machine in [('rg35xxplus', 'armhf', 40), ('h700', 'aarch64', 183),
                                  ('tg5040', 'aarch64', 183), ('tg5050', 'aarch64', 183),
                                  ('miyoomini', 'onion', 40)]:
    root = f'Tools/{platform}/LiuShang.pak/'
    paks[root+'launch.sh'] = ('miaui/native/pak.sh', 0o755, 0)
    paks[root+'liushang'] = ('.build/liushang.'+binary, 0o755, machine)
    paks.update(docs(root))
package('LiuShang-MinUI.zip', paks)
