# SPDX-License-Identifier: AGPL-3.0-only
"""Refresh the offline SiZhu source snapshot from a clean upstream checkout."""
import hashlib
import subprocess
import sys
import tarfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
repo = Path(sys.argv[1]).resolve()
src = repo / 'src'
def git(*args):
    return subprocess.check_output(['git', '-C', repo, *args], text=True).strip()

revision = git('rev-parse', 'HEAD')
if git('status', '--porcelain', '--untracked-files=no', '--', 'src'):
    raise SystemExit('Modified SiZhu source tree')
subprocess.run([sys.executable, 'tools/sizhu_engine.py'], cwd=src, check=True)
subprocess.run([sys.executable, 'sizhu-engine/tools/check.py', '--felucca', '.'], cwd=src, check=True)
subprocess.run([sys.executable, 'tools/build.py', '--headers-only'], cwd=src, check=True)
# The submodule supplies the engine, its registry and the generated adapter.
sys.path.insert(0, str(src/'tools'))
import sizhu_engine
excluded = {'src/sizhu-engine', *('src/'+f for f in sizhu_engine.FILES)}
files = {p for p in git('ls-files', 'src').splitlines() if p not in excluded
         if not p.startswith(('src/rfm1/', 'src/assets/fonts/', 'src/tests/'))}
files.add('src/tests/hostsim.c')
files.update('src/build/gen/'+p for p in (
    'ui_fonts.h','ui_icons.h','ui_keycaps.h','ui_palettes.h',
    'felucca_tables.h','felucca_fm6.h','felucca_adpcm.h','felucca_samples.h'))
out = root / 'vendor' / ('sizhu-'+revision[:7]+'.tar.xz')
with tarfile.open(out, 'w:xz') as archive:
    for name in sorted(files):
        with (repo / name).open('rb') as f:
            item = tarfile.TarInfo('upstream/'+name)
            item.size = (repo / name).stat().st_size
            archive.addfile(item, f)
print(revision, out.name, hashlib.sha256(out.read_bytes()).hexdigest())
