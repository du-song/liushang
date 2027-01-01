// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Bake the costly long-range form and register search. Keep the live decisions
// (phrasing, transformation, articulation, partners and percussion) on the synth.
const fs=require('node:fs')
const assert=require('node:assert/strict')
global.AudioWorkletProcessor=class{}
global.registerProcessor=(_,klass)=>global.River=klass
require('../generator/player.js')
const source=require('../generator/source.json')
const notes=[], rows=[], presets=[], ranges=[], defaults=[]
const voices=require('../firmware/voices.json').sizhu_id_by_liushang_id
for(let z=0;z<voices.length;z++) ranges.push(River.range(z))
for(let id=0;id<River.titleCount;id++){
 const preset=pal=>id?River.preset(id,pal):{...River.preset(7,pal),bpm:[72,60,100][pal??0]}
 const p=preset()
 defaults.push(p.palette)
 for(let pal=0;pal<3;pal++){
  const q=preset(pal)
  // Felucca LVL uses 0.5 dB per unit. Add 4 dB to the FM-1 defaults only.
  const levels=q.vol.map(level=>level?level+8:0)
  assert(q.voices.length===4&&q.voices.every(id=>Number.isInteger(id)&&id>=0&&id<voices.length))
  assert(levels.every(level=>level<=127))
  presets.push([q.bpm,q.size,q.space,q.density,q.variation,q.ornament,q.voices,levels])
 }
 for(let bank=0;bank<3;bank++){
  const seed=[141,34016,921209][bank]
  const cfg={...p,origin:id,fidelity:id?[100,70,40][bank]:0,lead:0,
   seed,offset:seed%source.length,mute:[0,0,0,0]}
  const r=Object.assign(Object.create(River.prototype),{cfg,source})
  r.score=River.score(cfg,source)
  assert.equal(r.score.length,30)
  for(let i=0;i<30;i++){
   const q=r.compose(i)
   const head=q.events.filter(e=>!e.role&&e.t===q.lead)
   assert(head.length&&head.length<=18&&head.length===r.score[i].line.length)
   rows.push([notes.length,q.length,head.length,q.lead])
   for(const {a,b,k,v} of head){
    assert(a>=0&&a<b&&b<=q.length&&q.length<128&&k>0&&k<128)
    notes.push([a,b,k,v])
   }
  }
 }
}
assert(notes.length<65536)
const list=v=>Array.isArray(v)?'{'+v.map(list).join(',')+'}':v
const table=(type,arr)=>'static const '+type+'={\n'+arr.map(list).join(',\n')+'\n};\n'
fs.writeFileSync('.build/score.h',table('uint8_t ls_default[]',defaults)
 +table(`uint8_t ls_range[${ranges.length}][3]`,ranges)+table('LS_Preset ls_sets[]',presets)
 +table('LS_Note ls_head[]',notes)+table('LS_Line ls_lines[]',rows)
 +'static const uint8_t ls_cut[6]='+list(River.chapters)+';\n')
console.log(notes.length,'melody attacks across',rows.length,'phrase templates')
