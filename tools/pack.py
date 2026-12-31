# SPDX-License-Identifier: AGPL-3.0-only
import base64
from pathlib import Path
import sys
import zipfile
from listener import bundle
root=Path(__file__).resolve().parents[1]
html=(root/'sim/panel.in').read_text()
for field,path in [('STYLES','panel.css'),('AUDIO_JS','audio.js'),('PANEL_JS','panel.js')]:
    html=html.replace(field,(root/'sim'/path).read_text())
titles_en=(root/'firmware/screen.c').read_text().split('ls_titles_en[]={',1)[1].split('};',1)[0]
html=html.replace('TAKE_TITLES_EN','['+titles_en+']')
wasm=base64.b64encode((root/'.build/panel.wasm').read_bytes()).decode()
html=html.replace('WASM_DATA',wasm)
(root/'Liushang-FM1.html').write_text(html)
bundle(wasm)
with zipfile.ZipFile(root/'Liushang-source.zip','w',zipfile.ZIP_DEFLATED) as out:
    for part in ['LICENSE','README.md','Makefile','.gitignore','firmware','tools','sim','rfm1','RemoteFM1Metadata.json','installer','docs','vendor','web']:
        f=root/part
        for p in sorted(f.rglob('*')) if f.is_dir() else [f]:
            if p.is_file() and not ({'cache','lamejs','__pycache__'} & set(p.relative_to(root).parts)) and p.name not in ('source.json','sim.h','sz.wasm','brush.woff','inter.woff','.DS_Store'):
                info=zipfile.ZipInfo(p.relative_to(root).as_posix())
                info.external_attr=(0o100755 if p.suffix=='.sh' else 0o100644)<<16
                out.writestr(info,p.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
    # Include only the verified engine sources, never Git metadata or build output.
    sys.path.insert(0, str(root/'upstream/src/tools'))
    import sizhu_engine
    for name in sorted(sizhu_engine.SOURCES):
        path='sizhu-engine/'+name
        info=zipfile.ZipInfo(path)
        info.external_attr=0o100644<<16
        out.writestr(info,(root/'upstream/src'/path).read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
