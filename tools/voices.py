# SPDX-License-Identifier: AGPL-3.0-only
"""Resolve permanent Liushang IDs against this build's SiZhu preset order."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def resolve(voices, slots):
    ids = voices['sizhu_id_by_liushang_id']
    if not 0 < len(ids) <= 256 or len(set(ids)) != len(ids):
        raise ValueError('Invalid Liushang ID table')
    if not 0 < len(slots) <= 256 or len(set(slots)) != len(slots):
        raise ValueError('Ambiguous SiZhu preset table')
    # Fail the build if a voice is missing. Never guess a substitute.
    missing = set(ids) - set(slots)
    if missing:
        raise ValueError(f'Missing SiZhu instrument IDs: {sorted(missing)}')
    positions = [slots.index(i) for i in ids]
    return positions


def display_names(voices, rows):
    """Use the engine's full names, indexed by the saved LiuShang voice ID."""
    names = {uid: name for uid, name, _ in rows}
    ids = voices['sizhu_id_by_liushang_id']
    for key, english in voices['display_en'].items():
        index = int(key)
        if not 0 <= index < len(ids) or key != str(index) or not english:
            raise ValueError(f'Invalid display voice {key}')
        yield index, names[ids[index]], english


def generate(rows):
    voices = json.loads((ROOT/'firmware/voices.json').read_text())
    slots = json.loads((ROOT/'upstream/src/registry/engine.json').read_text())['slots']
    positions = resolve(voices, slots)
    build = ROOT/'.build'
    build.mkdir(exist_ok=True)
    with (build/'ls_voices.h').open('w') as out:
        out.write('#pragma once\n#include <stdint.h>\n')
        out.write(f'enum {{ LS_VOICES={len(positions)} }};\n')
        out.write('static const uint8_t ls_engine_slot[LS_VOICES]={')
        out.write(','.join(map(str,positions))+'};\n')

    # Keep only the playable subset. The LCD and handheld fonts use these same strings.
    labels = list(display_names(voices, rows))
    with (build/'ls_names.h').open('w', encoding='utf8') as out:
        out.write('#pragma once\n')
        for col, suffix in [(1, ''), (2, '_en')]:
            out.write('static const char *const ls_instruments'+suffix+'[LS_VOICES]={\n')
            for row in labels:
                out.write(f'    [{row[0]}]={json.dumps(row[col], ensure_ascii=False)},\n')
            out.write('};\n')
