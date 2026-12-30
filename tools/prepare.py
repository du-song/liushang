# SPDX-License-Identifier: AGPL-3.0-only
"""Unpack the pinned, redistributable source dependencies offline."""
from hashlib import sha256
from pathlib import Path
import tarfile

ROOT = Path(__file__).resolve().parents[1]
ARCHIVES = {
    'sizhu-4a07fca': '15ca29a3ffa7a7b5d1a5462b945a0626ef77ccdbf6c00eb0ff41b34d3b983bf7',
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
