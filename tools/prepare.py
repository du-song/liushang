# SPDX-License-Identifier: AGPL-3.0-only
"""Unpack the pinned, redistributable source dependencies offline."""
from hashlib import sha256
from pathlib import Path
import sys
import tarfile
from voices import generate

ROOT = Path(__file__).resolve().parents[1]
ARCHIVES = {
    'sizhu-fa561bc': 'eefb753367c4e8e7a68563760e7a32f8287b87808fcf381a8b87840674a40892',
    'web-assets': '1f12a04841fb25af1b6fa686bcd257a1d2c47add6b5cdde2c9171ce6be1d4032',
}
for name, expected in ARCHIVES.items():
    path = ROOT / 'vendor' / (name + '.tar.xz')
    if sha256(path.read_bytes()).hexdigest() != expected:
        raise SystemExit('Unexpected source archive: ' + str(path))
    with tarfile.open(path) as tar:
        for entry in tar:
            if entry.isfile() and (ROOT / entry.name).resolve().is_relative_to(ROOT):
                entry.mode = 0o644
                tar.extract(entry, ROOT, filter='data')

# The host archive contains the export logic and lock, but no engine copies.
host = ROOT/'upstream/src'
repo = ROOT/'sizhu-engine'
if not (repo/'include/sizhu.h').is_file():
    raise SystemExit('Run git submodule update --init --recursive or use the full source ZIP')
sys.path.insert(0, str(host/'tools'))
import sizhu_engine as engine

pin = engine.pin_line(host)
commit = pin.split()[2]
if (repo/'.git').exists() and engine.revision(repo, 'HEAD') != commit:
    raise SystemExit('The engine submodule and FM-1 host pin differ')
data = engine.overlay({name: (repo/name).read_bytes() for name in engine.SOURCES})
if engine.lock_line(commit, data) != pin:
    raise SystemExit('The engine sources differ from the FM-1 host pin')
for name, content in data.items():
    target = host/name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(content)

generate()
