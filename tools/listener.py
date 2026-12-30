# SPDX-License-Identifier: AGPL-3.0-only
"""Build the self-contained QR player, reusing the firmware's title and patch IDs."""
import base64
import json
import re
from pathlib import Path

root=Path(__file__).resolve().parents[1]

def bundle(wasm):
    screen=(root/'firmware/screen.c').read_text()
    def array(name):
        return screen.split(name+'={',1)[1].split('};',1)[0]
    def patches(name):
        return dict(re.findall(r'\[(\d+)\]="([^"]+)"',array(name+'[54]')))
    native=patches('ls_instruments')
    latin=patches('ls_instruments_en')
    if not native or native.keys()!=latin.keys():
        raise ValueError('Instrument translation IDs differ')
    parts={label:latin[key] for key,label in native.items()}
    parts.update({'主阮':'Ruan I','伴阮':'Ruan II'})
    cuts=(root/'.build/score.h').read_text().split('ls_cut[6]={',1)[1].split('};',1)[0]
    js=(root/'sim/language.js').read_text()+'\n'+(root/'sim/listen.js').read_text()
    for tag,value in {
        'TAKE_TITLES':'['+array('ls_titles[]')+']',
        'TAKE_ENGLISH':'['+array('ls_titles_en[]')+']',
        'TAKE_PARTS':json.dumps(parts,ensure_ascii=False),
        'TAKE_CUTS':'['+cuts+']',
    }.items():
        js=js.replace(tag,value)
    page=(root/'sim/listen.in').read_text().replace('LISTEN_JS',js).replace('AUDIO_JS',(root/'sim/audio.js').read_text())
    (root/'.build/l.html').write_text(page.replace('WASM_DATA',wasm))

if __name__=='__main__':
    bundle(base64.b64encode((root/'.build/panel.wasm').read_bytes()).decode())
