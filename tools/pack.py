# SPDX-License-Identifier: AGPL-3.0-only
import base64
from pathlib import Path
import zipfile
root=Path(__file__).resolve().parents[1]
html=(root/'sim/panel.in').read_text()
for field,path in [('STYLES','panel.css'),('AUDIO_JS','audio.js'),('PANEL_JS','panel.js')]:
    html=html.replace(field,(root/'sim'/path).read_text())
html=html.replace('WASM_DATA',base64.b64encode((root/'.build/panel.wasm').read_bytes()).decode())
(root/'Liushang-FM1.html').write_text(html)
with zipfile.ZipFile(root/'Liushang-source.zip','w',zipfile.ZIP_DEFLATED) as out:
    for part in ['LICENSE','README.md','Makefile','.gitignore','firmware','tools','sim','installer','docs','vendor','web']:
        f=root/part
        for p in f.rglob('*') if f.is_dir() else [f]:
            if p.is_file() and not ({'cache','lamejs','__pycache__'} & set(p.parts)) and p.name not in ('source.json','sim.h','sz.wasm','brush.woff','inter.woff'):
                out.write(p,p.relative_to(root))
