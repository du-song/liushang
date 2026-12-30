# SPDX-License-Identifier: AGPL-3.0-only
from pathlib import Path
import base64,json,sys
def asset(name):
 return base64.b64encode(Path(name).read_bytes()).decode()
raw=json.load(open('theme.json'))
source=[]
splits=[0,4,13,22,26,35,41,50,55,60,68,len(raw)]
for i,j in zip(splits,splits[1:]):
 events=[]
 for a,b,n,v in raw[i:j]:
  on=round((a-raw[i][0])*.048)
  off=round((b-raw[i][0])*.048)
  if events and events[-1][0]==on: events.pop()
  events.append([on,min(max(off,on+1),32),n,v])
 source.append(events)
Path('source.json').write_text(json.dumps(source))
if "--score" not in sys.argv:
 ui=Path('ui.js').read_text().replace('VERSIONSHERE',Path('versions.js').read_text()).replace('AUDIOHERE',Path('audio.js').read_text()).replace('LAMEHERE',json.dumps(Path('lamejs/lame.min.js').read_text()))
 html=Path('index.in').read_text().replace('STYLEHERE',Path('style.css').read_text()).replace('SCRIPTJS',ui).replace('THEMESRC',json.dumps(source)).replace('PLAYERHERE',json.dumps(Path('player.js').read_text())).replace('MODHERE',asset('sz.wasm'))
 for file in ['inter.woff','brush.woff']:
  html=html.replace('@'+file,asset(file))
 Path('../Liushang.html').write_text(html)
