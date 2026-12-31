# SPDX-License-Identifier: AGPL-3.0-only
import json
from voices import ROOT, resolve, display_names

voices = json.loads((ROOT/'firmware/voices.json').read_text())
slots = json.loads((ROOT/'upstream/src/registry/engine.json').read_text())['slots']
# These are Liushang's original IDs, never offsets into a newer engine.
old = [2,33,97,248,1,12,16,15,22,19,9,95,151,160,34,37,39,42,109,101,115,
       110,117,129,136,127,128,162,166,225,190,210,8,26,138,121,156,226,167,
       47,43,123,163,191,169,206,38,25,45,91,211,120,249,250]
for order in (slots,slots[::-1],slots[7:]+slots[:7]):
    indexes = resolve(voices, order)
    assert [order[index] for index in indexes[:54]] == old
# The registry ID may exceed a byte. Only a compact, stable Liushang ID
# travels over USB or a QR link. Adding a model never renumbers an old ID.
extended = {'sizhu_id_by_liushang_id': old + [65535]}
permuted = [65535] + slots[::-1]
assert [permuted[index] for index in resolve(extended, permuted)] == old + [65535]
for invalid in (slots[1:],slots+[slots[0]]):
    try:
        resolve(voices, invalid)
    except ValueError:
        continue
    raise AssertionError('Missing or ambiguous preset silently mapped')
print('Original 54 Liushang IDs, permuted SiZhu presets, missing and duplicate IDs OK')

# Name lookup must survive slot reordering and omit non-menu instruments.
rows = [(uid, str(uid), ()) for uid in reversed(slots)]
labels = list(display_names(voices, rows))
assert len(labels) == 22 and all(name == str(old[i]) for i, name, _ in labels)
header = (ROOT/'.build/ls_names.h').read_text()
assert '[1]="二胡"' in header and '[33]="低音热瓦普"' in header and '[3]=' not in header
