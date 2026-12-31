# SPDX-License-Identifier: AGPL-3.0-only
"""Create the additional offline archives with explicit file lists and permissions."""
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import json
import subprocess

def package(name, contents):
    with ZipFile('dist/'+name, 'w') as archive:
        for target, (source, mode, machine) in contents.items():
            data = Path(source).read_bytes()
            if machine:
                assert data[:4] == b'\x7fELF' and int.from_bytes(data[18:20], 'little') == machine
                deps = subprocess.check_output(['readelf', '-d', source], text=True)
                if 'Garlic' in name:
                    assert 'NEEDED' not in deps
                else:
                    library = 'libSDL-1.2.so.0' if 'Onion' in name else 'libSDL2-2.0.so.0'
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
    'liushang/screenshot.png': ('dist/LiuShang-MiaUI.png', 0o644, 0),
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
