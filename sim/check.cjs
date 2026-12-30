// SPDX-License-Identifier: AGPL-3.0-only
const assert=require('node:assert/strict'),fs=require('node:fs')
const moduleData=new WebAssembly.Module(fs.readFileSync('.build/panel.wasm'))
function panel(seed=0x534f4e47,mode=0){
 const c=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 c._initialize();assert.equal(c.boot(seed,mode),44100)
 return c
}
const s=panel(),{input,status:S,advance}=s
const button=b=>{input(1,b,1);input(1,b,0)}
const turn=(id,n)=>input(0,id,n),pad=k=>{input(2,k,1);input(2,k,0)}
assert.equal(S(2),0);assert.equal(S(12),0);assert(S(0)&512);assert(!(S(0)&1024))
assert.equal(panel(123,0x4c53013f).status(2),0)
const previous=panel(0x12345678)
previous.input(0,2,10);previous.input(0,1,-1);previous.input(1,9,1)
for(const seed of [0,0xffffffff,previous.status(4)]){
 const restored=panel(seed,previous.status(20))
 assert.equal(restored.status(4)>>>0,seed>>>0)
 assert.deepEqual([restored.status(2),restored.status(6),restored.status(0)&(1024|512)],[10,1,0])
}
const roam=panel(951)
roam.input(1,10,1)
for(let n=0;n<4200&&roam.status(4)===951;n++)roam.advance(4410)
assert.notEqual(roam.status(4),951);assert(roam.status(0)&1024)
turn(2,7);assert.equal(S(5),80)
const first=S(4)
button(7);button(7);assert.equal(S(11),1)
button(11);assert.notEqual(S(4),first);input(1,11,1);advance(31000);input(1,11,0);assert.equal(S(4),first)
turn(2,1);assert.deepEqual([S(2),S(5),S(6),S(7)],[8,108,2,4])
button(0);turn(2,2);assert.deepEqual([S(5),S(6),S(12)],[92,2,1])
button(7);turn(0,1);button(7);assert.equal(S(4),first);assert.equal(S(12),1)
button(0);button(0);button(0)
button(10);advance(500);pad(0);advance(5000);pad(4);advance(36000)
assert.equal(S(10),1);advance(44000);assert.equal(S(10),0)
button(8);advance(44100*9);assert.equal(S(3),0)
button(8);pad(8);advance(44100*3);assert(S(3)>=18&&S(3)<24)
button(10);button(2);assert.equal(S(7),1);turn(6,-64);assert.equal(S(18),0)
pad(13);assert.equal(S(14),1);pad(22);assert.equal(S(14),0)
turn(2,1);button(10);turn(2,1);assert.equal(S(2),8);button(6);advance(4*44100);assert.equal(S(2),8)
turn(2,1);advance(10*44100);assert.equal(S(2),9);button(10)
for(let i=0;i<12;i++){button(11);button(7);button(7)}
assert.equal(S(11),8)
for(let id=0;id<=10;id++){
 for(const fidelity of [0,44,75,100]){
  const c=panel(4200+id)
  c.input(0,2,id)
  c.input(1,9,1) // Switch from continuous flow to one complete form.
  c.input(0,3,-64);c.input(0,3,fidelity/2)
  c.input(1,10,1)
  let step=0
  const seen=new Set()
  for(;step<4200&&!c.status(13);step++){
   assert(c.status(3)<30&&c.status(8)<c.status(19))
   seen.add(c.status(3));c.advance(4410)
  }
  assert.equal(seen.size,30);assert.equal(c.status(13),1)
  c.input(1,10,1);assert.equal(c.status(3),0)
 }
}
console.log('44 complete forms, transport, answer, mutes, ambience and eight session slots OK')
function render(id,seed=72100,seconds=10){
 const c=panel(seed)
 c.input(0,2,id);c.input(1,10,1)
 let peak=0,total=0,hash=1
 const blocks=Math.ceil(44100*seconds/128)
 for(let n=0;n<blocks;n++){
  const buf=new Int32Array(c.memory.buffer,c.process_audio(),256)
  for(const x of buf){
   peak=Math.max(peak,Math.abs(x));total+=x*x;hash=Math.imul(31,hash)+x|0
  }
 }
 let rms=Math.sqrt(total/(blocks*256))/32768
 assert(rms>.001&&peak<=32768)
 console.log('DSP',id,c.status(5),'BPM, RMS',rms.toFixed(3),'peak',(peak/32768).toFixed(3))
 return hash
}
for(let id=0;id<=10;id++)render(id)
assert.equal(render(7,13,4),render(7,13,4))
assert.notEqual(render(7,13,4),render(7,257,4))

const lcd=c=>new Uint16Array(c.memory.buffer,c.display(),240*240).slice()
const partNames=c=>Array.from({length:4},(_,i)=>{
 const mem=Buffer.from(c.memory.buffer),start=c.part_name(i)
 return mem.toString('utf8',start,mem.indexOf(0,start))
})
const levels=c=>[24,25,26,27].map(c.status)
const patches=c=>[29,30,31,32].map(c.status)
const tap=(c,id)=>{c.input(1,id,1);c.input(1,id,0)}
const holdRec=c=>{c.input(1,11,1);c.advance(30870);c.input(1,11,0)}
const choose=(c,t,delta)=>{
 if(c.status(9)!==3){
  if(c.status(9)!==1)tap(c,4)
  tap(c,4)
 }
 assert.equal(c.status(28),1)
 c.input(0,t+3,delta)
}
const nav=panel(615)
const frame=()=>lcd(nav)
const normalScreen=frame()
const artNav=()=>{
 tap(nav,6);assert.equal(nav.status(9),4)
 nav.advance(44100)
 return frame()
}
const stoppedArt=artNav()
assert.notDeepEqual(stoppedArt.slice(0,240*48),normalScreen.slice(0,240*48))
tap(nav,6);assert.equal(nav.status(9),5)
const helpScreen=frame()
nav.advance(5*44100);assert.deepEqual(frame(),helpScreen)
assert(nav.status(0)&64)
artNav()
tap(nav,5);nav.advance(13230);frame()
assert(nav.status(0)&32);assert.equal(nav.status(9),0)
tap(nav,7);assert.equal(nav.status(9),2)
artNav();assert.equal(nav.status(11),0)
tap(nav,4);assert.equal(nav.status(9),1);assert(nav.status(0)&16)
tap(nav,4);assert.equal(nav.status(9),3)
tap(nav,4);assert.equal(nav.status(9),1)
artNav();tap(nav,10);assert.equal(nav.status(9),0)
frame()
for(let i=0;i<57;i++){nav.advance(4410);frame()}
assert.equal(nav.status(38),1)
tap(nav,6);assert.deepEqual(frame(),helpScreen)
const pos=nav.status(8)
nav.advance(29000)
assert.notEqual(nav.status(8),pos)
tap(nav,6);assert.equal(nav.status(9),4)
nav.input(0,2,1);tap(nav,6);assert.equal(nav.status(9),4)
nav.advance(44100*8);assert.equal(nav.status(2),0)
tap(nav,6);assert.equal(nav.status(9),5)
tap(nav,5);assert.equal(nav.status(9),0)
tap(nav,10)
const rec=panel(789)
const seedAtStart=rec.status(4)
holdRec(rec);assert.equal(rec.status(4),seedAtStart)
rec.input(1,11,1);rec.advance(30869);assert.equal(rec.status(4),seedAtStart)
rec.input(1,11,0)
const newSeed=rec.status(4)
assert.notEqual(newSeed,seedAtStart)
rec.input(1,11,1);rec.advance(30869);assert.equal(rec.status(4),newSeed)
rec.advance(1);assert.equal(rec.status(4),seedAtStart)
rec.advance(2*44100);rec.input(1,11,0);assert.equal(rec.status(4),seedAtStart)
holdRec(rec);assert.equal(rec.status(4),newSeed)
rec.input(2,1,1);rec.input(2,1,0)
assert.equal(rec.status(4),newSeed)
rec.input(1,11,1);tap(rec,6);rec.input(1,11,0);assert.equal(rec.status(4),newSeed)
tap(rec,4);const mix1=lcd(rec)
tap(rec,4);const mix2=lcd(rec)
for(const [i,j] of [[217,193],[227,203]]){
 assert.equal(mix1[i*240],mix2[j*240])
 assert.notEqual(mix1[i*240],mix1[j*240])
}
const instrument=patches(rec),vol=levels(rec),expression=[15,16,17,18].map(rec.status)
for(let t=0;t<4;t++)rec.input(0,t+3,1)
assert.deepEqual(levels(rec),vol)
assert(patches(rec).every((z,t)=>z!==instrument[t]))
const picked=patches(rec)
tap(rec,4)
for(let t=0;t<4;t++)rec.input(0,t+3,-1)
assert.deepEqual(levels(rec),vol.map(v=>v-2))
assert.deepEqual([15,16,17,18].map(rec.status),expression)
tap(rec,5)
for(let t=0;t<4;t++)rec.input(0,t+3,1)
assert.deepEqual([15,16,17,18].map(rec.status),expression.map(n=>n+2))
assert.deepEqual(levels(rec),vol.map(v=>v-2))
assert.deepEqual(patches(rec),picked)
console.log('HOME from stopped, playing, auto fade, book, mixer and help, REC threshold and independent knob rows OK')
const instruments=new Set()
for(let id=0;id<11;id++)for(let pal=0;pal<3;pal++){
 const c=panel(57,0x4c530140|pal<<4|id)
 const initial=patches(c),unchanged=()=>[0,2,3,4,5,6,7,8,9,14,15,16,17,18,24,25,26,27].map(c.status)
 const choices=[[5,4,3,5],[5,7,3,5],[5,4,6,3]][pal]
 for(const page of [0,1]){
  tap(c,4)
  assert.equal(c.status(9),1)
  const before=lcd(c)
  tap(c,4)
  assert.equal(c.status(28),1)
  assert.notDeepEqual(lcd(c).slice(192*240),before.slice(192*240))
  const snapshot=unchanged()
  for(let t=0;t<4;t++){
   const seen=new Set()
   for(let i=0;i<choices[t];i++){
    choose(c,t,page?-1:1)
    const set=patches(c)
    seen.add(set[t]);instruments.add(set[t])
    assert.match(partNames(c)[t],/^[一-鿿]{1,5}$/)
    assert.deepEqual(set.map((z,j)=>t===j?initial[t]:z),initial)
    assert.deepEqual(unchanged(),snapshot)
    assert.equal(!!c.status(33),t<c.status(7))
   }
   assert.equal(seen.size,choices[t])
   assert.deepEqual(patches(c),initial)
  }
 }
}
assert.equal(instruments.size,22)
const voice=panel(352),stock=patches(voice)
choose(voice,0,1);assert.equal(partNames(voice)[0],'古琴')
voice.advance(3000);assert(!voice.status(34))
choose(voice,1,1);voice.advance(3600)
assert(!voice.status(34)&&voice.status(35))
voice.advance(14500);assert(!voice.status(35)&&!voice.status(33))
const kept=patches(voice)
tap(voice,7);tap(voice,7);tap(voice,11)
assert.deepEqual(patches(voice),kept)
voice.input(0,1,1);assert.notDeepEqual(patches(voice),kept)
tap(voice,7);voice.input(0,0,1);tap(voice,7)
assert.deepEqual(patches(voice),kept)
voice.input(0,2,1);holdRec(voice);assert.deepEqual(patches(voice),kept)
voice.input(0,1,1);voice.input(0,1,-1);assert.deepEqual(patches(voice),stock)
voice.input(2,13,1);choose(voice,0,1);assert(!voice.status(33));voice.input(2,13,1)
voice.input(2,26,1);choose(voice,0,1);assert(voice.status(22)&&!voice.status(33))
voice.input(2,26,0);assert(!voice.status(22))
choose(voice,0,1);tap(voice,10);assert(!voice.status(33))
voice.advance(15000)
const playTime=[0,3,4,8].map(voice.status)
choose(voice,2,2)
assert.deepEqual([0,3,4,8].map(voice.status),playTime)
assert(!voice.status(33))
tap(voice,5);assert.equal(voice.status(9),0)
tap(voice,7);assert.equal(voice.status(9),2);tap(voice,5);assert.equal(voice.status(9),0)
console.log('EDIT rows, GLO return, 22 instruments in 33 arrangements, muted parts, audition, live keys, recall and transport OK')
const playSweep=(c,frames)=>{
 const notes=[]
 let last=0
 for(let n=0;n<frames;n+=128){
  c.advance(Math.min(128,frames-n))
  if(c.status(22)!==last){
   last=c.status(22)
   if(last)notes.push([n,last])
  }
 }
 assert.equal(notes.length,8)
 assert(notes.every(([,k],i)=>i===0||k>notes[i-1][1]))
 assert(!c.status(22)&&!c.status(23))
 return notes
}
for(let id=0;id<11;id++)for(let pal=0;pal<3;pal++){
 const mode=0x4c530140|id|pal<<4,seed=560+id
 const c=panel(seed,mode),ref=panel(seed,mode)
 c.input(4,0,1)
 const seal=lcd(c)
 let area=0
 for(let i=0;i<seal.length;i++)if(seal[i]){
  const x=i%240,y=Math.floor(i/240)
  assert(x>=8&&x<=29&&y>=193&&y<=231,'unexpected light outside seal')
  area++
 }
 assert.equal(area,22*39-4)
 const notes=playSweep(c,44100)
 assert(Math.abs(notes[0][0]-6174)<128)
 const partial=lcd(c)
 assert.notDeepEqual(partial,seal)
 for(let i=0;i<seal.length;i++)if(seal[i])assert.equal(partial[i],seal[i])
 c.advance(30870);ref.advance(74970)
 const art=lcd(c),normal=lcd(ref)
 assert.deepEqual(art.slice(48*240,192*240),normal.slice(48*240,192*240))
 assert.notDeepEqual(art.slice(0,240*48),normal.slice(0,240*48))
 c.advance(44100);ref.advance(44100)
 assert.equal(c.status(21),0)
 assert.deepEqual(lcd(c),lcd(ref))
 assert.deepEqual([c.status(4),c.status(20),c.status(3),c.status(8),c.status(0)&1024],[seed,mode,0,0,0])
 tap(c,4)
 const names=partNames(c),mix=lcd(c),before=levels(c)
 assert(names.every(n=>/^[一-鿿]{1,5}$/.test(n)))
 assert.equal(new Set(names).size,4)
 if(id===0&&!pal)assert.deepEqual(before,[82,78,70,62])
 if(id===10&&pal===2)assert.deepEqual(names,['古琴','低音热瓦普','马头琴','堂鼓'])
 if(id===2&&pal===2)assert.deepEqual(names.slice(0,2),['主阮','伴阮'])
 c.input(0,3,-6)
 c.advance(2*44100) // Wait for the active control to lose its highlight.
 const changed=lcd(c)
 assert.deepEqual(changed.slice(192*240,216*240),mix.slice(192*240,216*240))
 assert.notDeepEqual(changed.slice(216*240),mix.slice(216*240))
 assert.equal(c.status(24),before[0]-12)
 c.input(2,13,1);assert.notDeepEqual(lcd(c).slice(216*240),changed.slice(216*240))
 c.input(2,13,1);assert.deepEqual(lcd(c).slice(216*240),changed.slice(216*240))
 assert.equal(c.status(24),before[0]-12)
}
const control=panel()
for(let i=0;i<4;i++){
 const base=lcd(control)
 control.input(0,i+3,-64)
 const selected=lcd(control)
 control.advance(2*44100)
 const zero=lcd(control)
 const label=f=>f.slice(216*240,234*240)
 assert.deepEqual(label(base),label(zero))
 assert.notDeepEqual(label(base),label(selected))
 const offset=234*240+5+59*i
 assert.equal(new Set(zero.slice(offset,offset+52)).size,1)
 control.input(0,i+3,64);control.advance(2*44100)
 const max=lcd(control)
 assert.deepEqual(label(zero),label(max))
 assert.equal(new Set(max.slice(offset,offset+52)).size,1)
 assert.notEqual(max[offset],zero[offset])
}
for(const delay of [0,18200,78000]){
 for(const input of [[1,10,1],[2,0,1],[0,2,1],[0,0,1],[1,5,1],[3,0,40]]){
  const a=panel(801),b=panel(801)
  a.input(4,0,1);a.advance(delay);b.advance(delay)
  a.input(...input);b.input(...input)
  assert(!a.status(21)&&!a.status(23))
  assert.deepEqual(lcd(a),lcd(b))
  a.advance(88200);b.advance(88200)
  for(const n of [0,2,3,4,5,8,9,20,21,22,23])assert.equal(a.status(n),b.status(n))
 }
}
const brush=panel()
brush.input(4,0,1);brush.advance(12345);brush.input(2,25,1)
assert.equal(brush.status(21),0)
const manual=playSweep(brush,88200)
assert(Math.abs(manual[7][0]-7*44100*15/brush.status(5))<128)
brush.input(1,10,1);brush.input(4,0,1);assert.equal(brush.status(21),0)
const welcome=panel()
welcome.input(4,0,1)
let loudest=0,tail=0
for(let i=0;i<1400;i++){
 const block=new Int32Array(welcome.memory.buffer,welcome.process_audio(),256)
 const peak=Math.max(...block.map(Math.abs))
 if(i<45)assert.equal(peak,0)
 if(i>1200)tail=Math.max(peak,tail)
 loudest=Math.max(loudest,peak)
}
assert(loudest>1000&&loudest<16384&&tail<10)
console.log('33 arrangements: eight-note opening, fixed seal, fades, interruptions, instrument labels and levels OK')
const imageHashes=new Set()
for(let id=0;id<=10;id++){
 for(const key of [1,3,5,8,10]){
  const a=panel(72100)
  if(id)a.input(0,2,id)
  a.input(2,key,1);a.input(2,key,0)
  a.input(1,10,1);a.input(1,10,0)
  const withControls=lcd(a)
  a.advance(44100*5-1)
  assert.deepEqual(lcd(a).slice(0,240*28),withControls.slice(0,240*28))
  const full=panel(72100)
  full.input(0,2,id);full.input(2,key,1);full.input(2,key,0)
  full.input(1,10,1);full.input(1,10,0)
  full.advance(44100*5)
  a.advance(1)
  const center=f=>f.slice(48*240,192*240)
  let art,prev=withControls
  for(let i=0;i<6;i++){
   if(i){a.advance(4410);full.advance(4410)}
   const shown=lcd(a)
   art=lcd(full)
   assert.deepEqual(center(shown),center(art))
   assert.notDeepEqual(shown.slice(0,240*28),prev.slice(0,240*28))
   if(i<5)assert.notDeepEqual(shown,art)
   else assert.deepEqual(shown,art)
   prev=shown
  }
  imageHashes.add(require('node:zlib').crc32(art))
  a.input(3,0,0) // Wake without moving the clock or changing the take.
  assert.deepEqual(lcd(a),art)
  for(let i=0;i<3;i++){
   a.advance(4410);full.advance(4410)
   assert.deepEqual(center(lcd(a)),center(lcd(full)))
  }
  assert.deepEqual(lcd(a).slice(0,240*28),withControls.slice(0,240*28))
  a.input(1,7,1)
  assert.notDeepEqual(lcd(a),art)
  a.advance(44100*6)
  assert.equal(a.status(9),2)
  assert.notDeepEqual(lcd(a).slice(0,240*28),art.slice(0,240*28))
 }
}
assert.equal(imageHashes.size,55)
const watch=panel(), blind=panel()
for (const p of [watch,blind])p.input(1,10,1)
for(let i=0;i<3000;i++){
 if(i===1500)for(const p of [watch,blind]){p.input(1,11,1);p.input(1,11,0)}
 if(i%32===0)lcd(watch)
 const pcm=p=>new Int32Array(p.memory.buffer,p.process_audio(),256)
 assert.deepEqual(pcm(watch),pcm(blind))
}
console.log('55 RGB565 scenes, idle, controls and audio with/without LCD OK')
