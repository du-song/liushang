# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
import json
from voices import ROOT, resolve, display_names

voices = json.loads((ROOT/'firmware/voices.json').read_text())
engine = json.loads((ROOT/'upstream/src/registry/engine.json').read_text())
slots, core = engine['slots'], engine['core']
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

# Keep all saved IDs, including the two high IDs at the end of the menu.
assert len(core) == 24 and set(core) == {old[i] for i, _, _ in labels} | {248, 129}
for order in (core, core[::-1]):
    indexes = resolve(voices, order, core=True)
    for uid, index in zip(old, indexes, strict=True):
        assert index == (order.index(uid) if uid in order else 255)
for invalid in (core[1:], core + [core[0]], [i for i in core if i != 129]):
    try:
        resolve(voices, invalid, core=True)
    except ValueError:
        continue
    raise AssertionError('Invalid Core bank accepted')
print('Core maps all 22 menu instruments, kit and suona to compact slots')
