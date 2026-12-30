# SPDX-License-Identifier: AGPL-3.0-only
import base64
from pathlib import Path
import zipfile
root=Path(__file__).resolve().parents[1]
html=(root/'sim/panel.in').read_text()
for field,path in [('STYLES','panel.css'),('AUDIO_JS','audio.js'),('PANEL_JS','panel.js')]:
    html=html.replace(field,(root/'sim'/path).read_text())
titles_en=(root/'firmware/screen.c').read_text().split('ls_titles_en[]={',1)[1].split('};',1)[0]
html=html.replace('TAKE_TITLES_EN','['+titles_en+']')
wasm=base64.b64encode((root/'.build/panel.wasm').read_bytes()).decode()
html=html.replace('WASM_DATA',wasm)
(root/'Liushang-FM1.html').write_text(html)
# The standalone player follows the firmware, including title IDs and chapter bounds.
titles=(root/'firmware/screen.c').read_text().split('ls_titles[]={',1)[1].split('};',1)[0]
cuts=(root/'.build/score.h').read_text().split('ls_cut[6]={',1)[1].split('};',1)[0]
js=(root/'sim/listen.js').read_text().replace('TAKE_TITLES','['+titles+']').replace('TAKE_CUTS','['+cuts+']')
page=(root/'sim/listen.in').read_text().replace('LISTEN_JS',js).replace('AUDIO_JS',(root/'sim/audio.js').read_text())
(root/'.build/l.html').write_text(page.replace('WASM_DATA',wasm))
with zipfile.ZipFile(root/'Liushang-source.zip','w',zipfile.ZIP_DEFLATED) as out:
    for part in ['LICENSE','README.md','Makefile','.gitignore','firmware','tools','sim','installer','docs','vendor','web']:
        f=root/part
        for p in f.rglob('*') if f.is_dir() else [f]:
            if p.is_file() and not ({'cache','lamejs','__pycache__'} & set(p.parts)) and p.name not in ('source.json','sim.h','sz.wasm','brush.woff','inter.woff'):
                out.write(p,p.relative_to(root))
