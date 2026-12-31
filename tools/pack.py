# SPDX-License-Identifier: AGPL-3.0-only
import base64
from pathlib import Path
import zipfile
root=Path(__file__).resolve().parents[1]
html=(root/'sim/panel.in').read_text()
for field,files in {'STYLES':['panel.css'], 'AUDIO_JS':['audio.js','worklet.js'],
                    'PANEL_JS':['controls.js','panel.js']}.items():
    html=html.replace(field,'\n'.join((root/'sim'/path).read_text() for path in files))
titles_en=(root/'firmware/screen.c').read_text().split('ls_titles_en[]={',1)[1].split('};',1)[0]
html=html.replace('TAKE_TITLES_EN','['+titles_en+']')
wasm=base64.b64encode((root/'.build/panel.wasm').read_bytes()).decode()
html=html.replace('WASM_DATA',wasm)
(root/'Liushang-FM1.html').write_text(html)
with zipfile.ZipFile(root/'Liushang-source.zip','w',zipfile.ZIP_DEFLATED) as out:
    for part in ['LICENSE','README.md','Makefile','.gitignore','firmware','tools','sim','rfm1','RemoteFM1Metadata.json','docs','generator']:
        f=root/part
        for p in sorted(f.rglob('*')) if f.is_dir() else [f]:
            if p.is_file() and not ({'cache','__pycache__'} & set(p.relative_to(root).parts)) and p.name not in ('source.json','sim.h','sz.wasm','.DS_Store'):
                info=zipfile.ZipInfo(p.relative_to(root).as_posix())
                info.external_attr=(0o100755 if p.suffix=='.sh' else 0o100644)<<16
                out.writestr(info,p.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
    # Use the same inputs for a source ZIP as for the submodule build.
    for name in (root/'.build/host-files').read_text().splitlines():
        path='fm1-host/src/'+name
        info=zipfile.ZipInfo(path)
        info.external_attr=(0o100755 if path.endswith('.sh') else 0o100644)<<16
        out.writestr(info,(root/path).read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
