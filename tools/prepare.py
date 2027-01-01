# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Stage the pinned FM-1 host and its nested engine without modifying either."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from voices import generate

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--bank', choices=('core', 'full'), default='core')
args = parser.parse_args()

ROOT = Path(__file__).resolve().parents[1]
source = ROOT / 'fm1-host/src'
repo = source / 'sizhu-engine'
host = ROOT / 'upstream/src'
if not (repo / 'include/sizhu.h').is_file():
    raise SystemExit('Run git submodule update --init --recursive or use the full source ZIP')
sys.path.insert(0, str(source / 'tools'))
import sizhu_engine as engine

pin = engine.pin_line(source)
commit = pin.split()[2]
if (repo / '.git').exists() and engine.revision(repo, 'HEAD') != commit:
    raise SystemExit('The engine submodule and FM-1 host pin differ')
data = engine.overlay({name: (repo/name).read_bytes() for name in engine.SOURCES})
if engine.lock_line(commit, data) != pin:
    raise SystemExit('The engine sources differ from the FM-1 host pin')

# A source ZIP already contains exactly this selection of tracked inputs.
if (source.parent / '.git').exists():
    files = subprocess.check_output(['git', 'ls-files'], cwd=source, text=True).splitlines()
else:
    files = [p.relative_to(source).as_posix() for p in source.rglob('*')
             if p.is_file() and '__pycache__' not in p.parts]
inputs = {name for name in files if name not in engine.FILES and name != 'sizhu-engine'
          and not name.startswith(('rfm1/', 'tests/', 'sizhu-engine/'))}
inputs.add('tests/hostsim.c')
for name in sorted(inputs):
    target = host/name
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source/name, target)
for name, content in data.items():
    target = host/name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(content)

inputs.update('sizhu-engine/' + name for name in engine.SOURCES)
(ROOT/'.build').mkdir(exist_ok=True)
(ROOT/'.build/host-files').write_text(''.join(name+'\n' for name in sorted(inputs)))
subprocess.run([sys.executable, 'tools/build.py', '--headers-only'], cwd=host, check=True)
# Use the verified engine registry, not the host’s separate CTIS catalog.
sys.path.insert(0, str(host/'sizhu-engine/tools'))
from sizhu_registry import display_rows
generate(display_rows(), args.bank)
