# SPDX-License-Identifier: AGPL-3.0-only
"""Bundle the tested USB MIDI client, matching firmware and a panel capture."""
from pathlib import Path
from hashlib import sha256
from base64 import b64encode
import re

root = Path(__file__).resolve().parents[1]
src = root/'installer'
output = root/'dist'
fw = output/'liushang-ls09.fwsc'
digest = sha256(fw.read_bytes()).hexdigest()
if (output/'SHA256SUMS').read_text().split() != [digest, fw.name]:
    raise SystemExit('Mismatched firmware checksum')
libs = '\n'.join(re.sub(r'^export ', '', p.read_text(), flags=re.M)
                 for p in sorted((src/'vendor').glob('*.js')))
html = (src/'index.in').read_text()
for key, value in {
    'LIBRARIES':libs,
    'PACKAGE':b64encode(fw.read_bytes()).decode(),
    'SHA':digest,
    'APP':(root/'sim/language.js').read_text()+'\n'+(src/'app.js').read_text(),
    'SEAL':b64encode((root/'.build/seal.png').read_bytes()).decode(),
    'ART':b64encode((root/'.build/river.png').read_bytes()).decode()
}.items():
    html = html.replace('__'+key+'__', value)
(output/'Liushang-Install.html').write_text(html)
