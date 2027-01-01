# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
from pathlib import Path
import json
# Only prepare the phrase templates consumed by tools/score.cjs.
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
