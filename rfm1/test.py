# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Run the packaged core with real panel events and both FM-1 identity queries."""
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, 'upstream/src/tools')
from fm1_install import HS_QUERY, HS_FULL, parse_identity

runner, package, product = sys.argv[1:]


def play(*args):
    log = subprocess.check_output([runner, '--seconds', '1', '--readouts', *args, package], text=True)
    print(log.splitlines()[-1])
    return log


with tempfile.TemporaryDirectory() as tmp:
    query = Path(tmp) / 'query.syx'
    reply = Path(tmp) / 'reply.syx'
    flash = Path(tmp) / 'flash.bin'
    query.write_bytes(HS_QUERY + HS_FULL)
    # Exercise the three knob banks, save the second theme and start playback.
    log = play('--frame-ms', '33', '--settle', '3800',
               '--turn', 'PRESETS@800:1', '--turn', 'SELECT@1000:2',
               '--press', 'EDIT@1350', '--press', 'EDIT@1700', '--press', 'GLO@2050',
               '--press', 'SAVE@2300', '--press', 'SAVE@2590', '--press', 'PLAY@2920',
               '--sysex', query, '--midi-out', reply, '--flash-out', flash,
               '--expect-ui', 'theme 2 texture 1 tempo 68 play 1 slots 1')
    for label in ('FIDELITY', 'LEVEL 1', 'VOICE 1'):
        assert f'"{label}"' in log, log
    short, full, end = reply.read_bytes().split(b'\xf7')
    assert not end and parse_identity(short + b'\xf7').text == product[:8]
    assert parse_identity(full + b'\xf7').text == product
    assert flash.stat().st_size == 1024 * 1024
    log = play('--flash-in', flash, '--expect-ui', 'slots 1')
    assert 'theme 2 ' in log
    query.write_bytes(bytes([240,125,70,76,110,1,247]))
    play('--flash-in', flash, '--sysex', query, '--midi-out', reply)
    data = reply.read_bytes()
    assert data[:7] == bytes([240,125,70,76,110,1,0]) and len(data)==274 and data[-1]==247, data[:12]
    assert data[13:16] == bytes([2, 1, 68])  # Format, theme ID, BPM after the high-bit mask.
    # Keep bytes outside the two dedicated sectors as sentinels.
    cleared = Path(tmp) / 'cleared.bin'
    events = ('--frame-ms', '33', '--settle', '4800', '--flash-in', flash,
              '--press', 'SAVE@1100', '--press', 'REC@1450')
    play(*events, '--press', 'REC@1850+1200', '--expect-ui', 'slots 1')
    for foreign in (False, True):
        original = bytearray(flash.read_bytes())
        if foreign:
            original[0xfa000:0xfc000] = b'?' * 8192
            flash.write_bytes(original)
        play(*events, '--press', 'REC@1850+2300', '--flash-out', cleared, '--expect-ui', 'slots 0')
        original[0xfa000:0xfc000] = bytes([255]) * 8192
        assert cleared.read_bytes() == original
        play('--flash-in', cleared, '--press', 'SAVE@1000', '--press', 'SAVE@1400',
             '--flash-out', flash, '--expect-ui', 'slots 1')
        play('--flash-in', flash, '--expect-ui', 'slots 1')
    print(f'RemoteFM1 verified {product}, panel controls, audio, LCD and saved takes.')
