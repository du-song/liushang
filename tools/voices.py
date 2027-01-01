# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Resolve permanent Liushang IDs against this build's SiZhu preset order."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def resolve(voices, slots, *, core=False):
    ids = voices['sizhu_id_by_liushang_id']
    if not 0 < len(ids) <= 256 or len(set(ids)) != len(ids):
        raise ValueError('Invalid Liushang ID table')
    if not 0 < len(slots) <= 256 or len(set(slots)) != len(slots):
        raise ValueError('Ambiguous SiZhu preset table')
    # Keep every historical ID. Core only needs the menu plus kit and suona.
    required = set(ids)
    if core:
        required = {ids[int(key)] for key in voices['display_en']} | {248, 129}
        if len(slots) >= 256 or not set(slots) <= set(ids):
            raise ValueError('Invalid Core preset table')
    missing = required - set(slots)
    if missing:
        raise ValueError(f'Missing SiZhu instrument IDs: {sorted(missing)}')
    positions = {uid: slot for slot, uid in enumerate(slots)}
    return [positions.get(i, 255) for i in ids]


def display_names(voices, rows):
    """Use the engine's full names, indexed by the saved LiuShang voice ID."""
    names = {uid: name for uid, name, _ in rows}
    ids = voices['sizhu_id_by_liushang_id']
    for key, english in voices['display_en'].items():
        index = int(key)
        if not 0 <= index < len(ids) or key != str(index) or not english:
            raise ValueError(f'Invalid display voice {key}')
        yield index, names[ids[index]], english


def generate(rows, bank):
    voices = json.loads((ROOT/'firmware/voices.json').read_text())
    engine = json.loads((ROOT/'upstream/src/registry/engine.json').read_text())
    core = bank == 'core'
    slots = engine['core' if core else 'slots']
    positions = resolve(voices, slots, core=core)
    build = ROOT/'.build'
    build.mkdir(exist_ok=True)
    with (build/'ls_voices.h').open('w') as out:
        out.write('#pragma once\n#include <stdint.h>\n')
        if core:
            out.write('#define SIZHU_BANK_CORE 1\n')
        out.write(f'enum {{ LS_VOICES={len(positions)}, LS_BANK_COUNT={len(slots)} }};\n')
        out.write('static const uint8_t ls_engine_slot[LS_VOICES]={')
        out.write(','.join(map(str,positions))+'};\n')
        out.write('static inline int ls_slot_for_voice(unsigned id){\n'
                  '    if(id>=LS_VOICES || ls_engine_slot[id]>=LS_BANK_COUNT)return -1;\n'
                  '    return ls_engine_slot[id];\n}\n')

    # Keep only the playable subset. The LCD and handheld fonts use these same strings.
    labels = list(display_names(voices, rows))
    with (build/'ls_names.h').open('w', encoding='utf8') as out:
        out.write('#pragma once\n')
        for col, suffix in [(1, ''), (2, '_en')]:
            out.write('static const char *const ls_instruments'+suffix+'[LS_VOICES]={\n')
            for row in labels:
                out.write(f'    [{row[0]}]={json.dumps(row[col], ensure_ascii=False)},\n')
            out.write('};\n')
