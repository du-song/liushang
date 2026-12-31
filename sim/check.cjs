// SPDX-License-Identifier: AGPL-3.0-only
const assert=require('node:assert/strict'),fs=require('node:fs')
const moduleData=new WebAssembly.Module(fs.readFileSync('.build/panel.wasm'))
function panel(seed=0x534f4e47,mode=0){
 const c=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 c._initialize();assert.equal(c.boot(seed,mode),44100)
 return c
}
const s=panel(),{input,status:S,advance}=s
const titleCount=s.title_count(),startMode=s.start_mode
const button=b=>{input(1,b,1);input(1,b,0)}
const turn=(id,n)=>input(0,id,n),pad=k=>{input(2,k,1);input(2,k,0)}
assert.equal(S(2),0);assert.equal(S(12),0);assert(S(0)&512);assert(!(S(0)&1024))
assert.equal(S(20),0x4c530340) // First boot: English, roaming, first theme.
assert.equal(panel(123,0x4c53013f).status(20),S(20)) // Invalid saved mode.
const previous=panel(0x12345678)
previous.input(0,2,10);previous.input(0,1,-1);previous.input(1,9,1);previous.input(1,9,0);previous.input(1,9,1)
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
button(3);turn(2,2);assert.deepEqual([S(5),S(6),S(12)],[92,2,1])
button(7);button(12);input(1,7,1);advance(30870);input(1,7,0)
assert.equal(S(4),first);assert.equal(S(12),0)
button(10);advance(500);pad(0);advance(5000);pad(4);advance(36000)
assert.equal(S(10),1);advance(44000);assert.equal(S(10),0)
button(8);assert.equal(S(9),6);advance(44100*9);assert(S(3)>0);assert.equal(S(9),6)
button(8);pad(8);advance(44100*3);assert(S(3)>=18&&S(3)<24)
button(10);button(2);assert.equal(S(7),1);turn(6,-64);assert.equal(S(18),0)
pad(13);assert.equal(S(14),1);pad(22);assert.equal(S(14),0)
turn(2,1);button(10);turn(2,1);assert.equal(S(2),8);button(6);advance(4*44100);assert.equal(S(2),8)
turn(2,1);advance(10*44100);assert.equal(S(2),9);button(10)
for(let i=0;i<12;i++){button(11);button(7);button(7);if(S(41))button(7)}
assert.equal(S(11),8)
for(let id=0;id<titleCount;id++){
 for(const fidelity of [0,44,75,100]){
  const c=panel(4200+id)
  c.input(0,2,id)
  c.render_once() // Offline exports contain a single complete form.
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
console.log(titleCount*4,'complete forms, transport, answer, mutes, ambience and eight fixed slots OK')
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
for(let id=0;id<titleCount;id++)render(id)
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
const loadSlot=c=>{c.input(1,7,1);c.advance(30870);c.input(1,7,0)}
const slotData=c=>new Uint8Array(c.memory.buffer,c.slot_data(),c.slot_size())
const params=c=>[2,4,5,6,7,12,14,15,16,17,18,24,25,26,27,29,30,31,32,43,33].map(c.status)
const book=panel(0)
tap(book,7);assert.equal(book.status(39),1);tap(book,12);assert.equal(book.status(39),8)
loadSlot(book);assert.equal(book.status(9),2);assert(!book.status(40))
tap(book,13);assert.equal(book.status(39),1);tap(book,6)
tap(book,3);tap(book,1);tap(book,9);tap(book,12)
book.input(0,0,19);book.input(0,6,-7)
tap(book,4);book.input(0,3,-5);choose(book,1,1);book.input(2,13,1)
const take=params(book);assert.equal(book.status(45),2)
tap(book,7);tap(book,7);assert.equal(book.status(42),1)
tap(book,7);assert.equal(book.status(39),2)
tap(book,12);tap(book,7);assert(book.status(41));tap(book,13);assert(!book.status(41))
tap(book,6);assert.equal(book.status(42),1)
const fresh=panel(212)
const exportBook=slotData(book).slice()
assert.equal(book.status(44),0)
assert.equal(exportBook.length,228)
assert.deepEqual([...exportBook.slice(0,3)],[1,2,0])
// Reject unsupported entries without applying a partial book.
const invalidBook=exportBook.slice()
invalidBook.set(exportBook.subarray(0,28),28);invalidBook[29]=1;invalidBook[224]=3
const updated=panel(111)
slotData(updated).set(invalidBook)
assert.equal(updated.slot_load(),0);assert.equal(updated.status(42),0)
const roaming=exportBook.slice()
roaming[9]|=128
slotData(updated).set(roaming)
assert.equal(updated.open_take(),0)
assert.equal(updated.slot_load(),1)
assert.deepEqual(slotData(updated).slice(),exportBook)
const isolated=panel(193)
tap(isolated,13)
const original=params(isolated)
for(const field of [0,1,2,...(titleCount<256?[7]:[]),8,9,10,17,18,19,20,21,22,23,27]){
 const bytes=slotData(isolated)
 bytes.set(exportBook.subarray(0,28));bytes[field]=255
 assert.equal(isolated.open_take(),0)
 assert.deepEqual(params(isolated),original)
}
slotData(isolated).set(exportBook.subarray(0,28))
assert.equal(isolated.open_take(),1)
assert.deepEqual(params(isolated),take);assert.equal(isolated.status(45),1)
assert.equal(isolated.status(44),2)
assert.equal(isolated.status(40),0)
slotData(fresh).set(exportBook);assert.equal(fresh.slot_load(),1)
assert.equal(fresh.status(44),1)
tap(fresh,13)
tap(fresh,7);tap(fresh,12)
fresh.input(1,7,1);fresh.advance(30869);assert.equal(fresh.status(9),2)
fresh.advance(1);fresh.input(1,7,0);assert.equal(fresh.status(9),0)
assert.deepEqual(params(fresh),take);assert.equal(fresh.status(45),1)
assert.equal(fresh.status(44),2)
tap(fresh,12);holdRec(fresh);assert.equal(fresh.status(44),1)
tap(fresh,12);holdRec(fresh);assert.equal(fresh.status(44),0)
assert.deepEqual(params(fresh),take);assert.equal(fresh.status(45),1)
assert(!fresh.status(42));assert.equal(fresh.status(3),0)
for(const field of [0,1,2,...(titleCount<256?[7]:[]),8,9,10,17,18,19,20,21,22,23,27]){
 slotData(fresh)[field]=255;assert.equal(fresh.slot_load(),0)
}
assert.deepEqual(slotData(fresh).slice(),exportBook)
tap(fresh,11);tap(fresh,7);tap(fresh,12);tap(fresh,7);tap(fresh,7)
assert.equal(fresh.status(42),1);assert.equal(fresh.status(40),1)
assert.notDeepEqual(slotData(fresh).slice(),exportBook)
const makeSynth=Function(fs.readFileSync('sim/audio.js','utf8')+';return synth')()
let snap
const rejected=makeSynth(moduleData,0,d=>{snap=d},0,Array.from(invalidBook))
for(let i=0;i<2;i++)for(const down of [1,0])rejected.input([1,7,down])
rejected.frame()
assert(snap.bookError&&!snap.saved)
const local=makeSynth(moduleData,0,d=>{snap=d})
for(let i=0;i<2;i++)for(const down of [1,0])local.input([1,7,down])
local.frame();assert.equal(snap.saved.length,228)
const again=makeSynth(moduleData,2,d=>{snap=d},0,JSON.parse(JSON.stringify(snap.saved)))
again.frame();assert.equal(snap.state[11],1)
console.log('Live octave independent of SAVE and REC, OCT wrap, overwrite guard, 700 ms load, persistent mix, zero seed and simulator restart OK')
// Check the actual panel wiring and every plucked patch, including both
// ends of the keyboard where the former range folding aliased A and H.
const whites=[0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26]
const whiteMask=whites.reduce((mask,k)=>mask|1<<k,0)
for(let id=0;id<titleCount;id++){
 const c=panel(0,startMode(id,0,1,0))
 for(let z=0;z<5;z++){
  if(z)choose(c,0,1)
  tap(c,12);tap(c,12)
  for(let oct=-1;oct<=1;oct++){
   if(oct>-1)tap(c,13)
   const base=(id?43:38)+oct*12
   for(let j=0;j<16;j++){
    const k=whites[j]
    c.input(2,k,1)
    assert.equal(c.status(22),base+12*Math.floor(j/5)+[0,2,5,7,10][j%5])
    assert.equal(c.status(1)&whiteMask,1<<k)
    c.input(2,k,0)
    assert.equal(c.status(1)&whiteMask,0);assert(!c.status(22))
   }
  }
 }
}
const stacked=panel()
stacked.input(2,0,1);stacked.input(2,9,1)
assert.equal(stacked.status(22),50);assert.equal(stacked.status(1)&whiteMask,513)
stacked.input(2,9,0);assert.equal(stacked.status(22),38);assert.equal(stacked.status(1)&whiteMask,1)
tap(stacked,13);assert.equal(stacked.status(1)&whiteMask,1)
stacked.input(2,0,0);assert.equal(stacked.status(1)&whiteMask,0)
console.log('White keys: A D2 / H D3, 3360 pitch and lamp pairs, stacked releases OK')
// At 44.1 kHz, HOME is a tap through frame 30,869 and a hold at 30,870.
// Polling the display during the press must never navigate early.
const home=(c,n=30870)=>{
 c.input(1,6,1);c.advance(n);c.input(1,6,0)
}
const firstBoot=panel()
home(firstBoot)
assert.equal(firstBoot.status(20),0x4c530140)
assert.equal(panel(firstBoot.status(4),firstBoot.status(20)).status(20),0x4c530140)
const lang=panel(0xffffffff,0x4c530168)
const zhMain=lcd(lang)
lang.input(1,6,1);lang.advance(30869)
assert.equal(lang.status(9),0);assert.deepEqual(lcd(lang).slice(0,240*48),zhMain.slice(0,240*48))
lang.advance(1);assert.equal(lang.status(20),0x4c530368)
lang.advance(44100*3);lang.input(1,6,0)
assert.equal(lang.status(9),0);assert.equal(lang.status(20),0x4c530368)
const enMain=lcd(lang)
assert.notDeepEqual(enMain.slice(0,240*48),zhMain.slice(0,240*48))
const restarted=panel(lang.status(4),lang.status(20))
assert.deepEqual(lcd(restarted).slice(0,240*48),enMain.slice(0,240*48))
home(lang,30869);assert.equal(lang.status(9),4)
lang.advance(44100);lcd(lang)
tap(lang,6);assert.equal(lang.status(9),5)
const englishHelp=lcd(lang)
home(lang);assert.equal(lang.status(9),5);assert.notDeepEqual(lcd(lang),englishHelp)
home(lang);assert.deepEqual(lcd(lang),englishHelp)
tap(lang,6);home(lang);assert.equal(lang.status(9),4)
const feedback=lcd(lang).slice(108*240,124*240)
lang.advance(55000);assert.notDeepEqual(lcd(lang).slice(108*240,124*240),feedback)
for(const [button,page] of [[4,1],[4,3],[7,2]]){
 tap(lang,button);assert.equal(lang.status(9),page)
 home(lang);assert.equal(lang.status(9),page)
}
tap(lang,7);assert.equal(lang.status(11),1)
const saved=()=>Buffer.from(new Uint8Array(lang.memory.buffer,lang.slot_data(),lang.slot_size()))
const bookBefore=saved()
tap(lang,7);tap(lang,12);assert.equal(lang.status(39),1)
home(lang);assert.equal(lang.status(39),1);assert.deepEqual(saved(),bookBefore)
tap(lang,8);const code=lcd(lang)
home(lang);assert.equal(lang.status(9),6)
const translatedCode=lcd(lang)
// Only the title changes language. Preserve the QR, quiet zone and landscape.
assert.notDeepEqual(translatedCode.slice(0,30*240),code.slice(0,30*240))
assert.deepEqual(translatedCode.slice(30*240),code.slice(30*240))
tap(lang,8);assert.equal(lang.status(9),2)
const beforeLoad=lang.status(20)
lang.input(1,7,1);lang.advance(30870);lang.input(1,7,0)
assert.equal(lang.status(20),beforeLoad);assert.deepEqual(saved(),bookBefore)
lang.input(1,6,1);tap(lang,4);lang.advance(44100);lang.input(1,6,0)
assert.equal(lang.status(20),beforeLoad);assert.equal(lang.status(9),1)
const fading=panel()
tap(fading,10)
for(let i=0;i<60;i++){fading.advance(4410);lcd(fading)}
assert.equal(fading.status(38),1)
fading.input(1,6,1)
for(let i=0;i<6;i++){fading.advance(4410);lcd(fading);assert.equal(fading.status(38),1)}
fading.advance(4410);fading.input(1,6,0)
assert.equal(fading.status(9),4);assert.equal(fading.status(20)&512,0)
tap(fading,6);assert.equal(fading.status(9),5)
// The same seed, including a queued title change, must sound identical.
const pair=[panel(1580),panel(1580)]
for(const p of pair){tap(p,10);p.input(0,2,3)}
pair[0].input(1,6,1)
for(let j=0;j<400;j++){
 const pcm=pair.map(p=>new Int32Array(p.memory.buffer,p.process_audio(),256))
 assert.deepEqual(pcm[0],pcm[1])
}
pair[0].input(1,6,0)
for(const p of pair){p.advance(44100*10);assert.equal(p.status(2),3)}
assert.equal(pair[0].status(4),pair[1].status(4))
assert.equal(pair[0].status(20)^pair[1].status(20),512)
console.log('HOME tap, hold, language persistence, all pages, auto fade, slots, QR and unchanged PCM OK')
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
assert.deepEqual([15,16,17,18].map(rec.status),expression.map(n=>5*(Math.round(n/5)+1)))
assert.deepEqual(levels(rec),vol.map(v=>v-2))
assert.deepEqual(patches(rec),picked)
console.log('HOME from stopped, playing, auto fade, book, mixer and help, REC threshold and independent knob rows OK')
const instruments=new Set()
for(let id=0;id<titleCount;id++)for(let pal=0;pal<3;pal++){
 const c=panel(57,startMode(id,pal,1,0))
 const initial=patches(c),unchanged=()=>[0,2,3,4,5,6,7,8,9,14,15,16,17,18,24,25,26,27].map(c.status)
 const choices=[[5,4,4,5],[5,7,3,5],[5,4,6,3]][pal]
 for(const page of [0,1]){
  if(page)home(c)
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
    assert.match(partNames(c)[t],page?/^[A-Z][a-zA-Z ]+$/:/^[一-鿿]{1,5}$/)
    assert.deepEqual(set.map((z,j)=>t===j?initial[t]:z),initial)
    assert.deepEqual(unchanged(),snapshot)
    c.advance(4100)
    assert(!c.status(22)&&![34,35,36,37].some(c.status))
   }
   assert.equal(seen.size,choices[t])
   assert.deepEqual(patches(c),initial)
  }
 }
}
assert.equal(instruments.size,22)
// Through the actual mixer, listen past the former delayed preview window.
const silent=panel(823)
for(let i=0;i<4;i++){
 choose(silent,i,1)
 for(let j=0;j<150;j++){
  const buf=new Int32Array(silent.memory.buffer,silent.process_audio(),256)
  assert(buf.every(x=>Math.abs(x)<=1),'unexpected note on instrument change')
 }
}
const voice=panel(352),stock=patches(voice)
choose(voice,0,1);assert.equal(partNames(voice)[0],'Guqin')
voice.advance(3000);assert(!voice.status(34))
choose(voice,1,1);voice.advance(3600)
assert(!voice.status(34)&&!voice.status(35))
voice.advance(14500);assert(!voice.status(35))
const kept=patches(voice)
tap(voice,7);tap(voice,7);tap(voice,11)
assert.deepEqual(patches(voice),kept)
voice.input(0,1,1);assert.notDeepEqual(patches(voice),kept)
tap(voice,7);tap(voice,12);loadSlot(voice)
assert.deepEqual(patches(voice),kept)
voice.input(0,2,1);holdRec(voice);assert.deepEqual(patches(voice),kept)
voice.input(0,1,1);voice.input(0,1,-1);assert.deepEqual(patches(voice),stock)
voice.input(2,13,1);choose(voice,0,1);assert(!voice.status(22));voice.input(2,13,1)
voice.input(2,26,1);choose(voice,0,1);assert(!voice.status(22))
voice.input(2,26,0);assert(!voice.status(22))
choose(voice,0,1);tap(voice,10);assert(!voice.status(22))
voice.advance(15000)
const playTime=[0,3,4,8].map(voice.status)
choose(voice,2,2)
assert.deepEqual([0,3,4,8].map(voice.status),playTime)
assert(!voice.status(22))
tap(voice,5);assert.equal(voice.status(9),0)
tap(voice,7);assert.equal(voice.status(9),2);tap(voice,5);assert.equal(voice.status(9),0)
console.log('EDIT rows, GLO return, 22 instruments in both languages across all arrangements, muted parts, silent changes, live keys, recall and transport OK')
const playSweep=(c,frames,expected=8,releaseAt=Infinity)=>{
 const notes=[]
 let last=0
 for(let n=0;n<frames;n+=128){
  if(n>=releaseAt){c.input(2,25,0);releaseAt=Infinity}
  c.advance(Math.min(128,frames-n))
  if(c.status(22)!==last){
   last=c.status(22)
   if(last)notes.push([n,last])
  }
 }
 if(expected)assert.equal(notes.length,expected)
 assert(notes.every(([,k],i)=>i===0||k!==notes[i-1][1]))
 assert(!c.status(22)&&!c.status(23))
 return notes
}
for(let id=0;id<titleCount;id++)for(let pal=0;pal<3;pal++){
 const mode=startMode(id,pal,1,0),seed=560+id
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
 tap(c,7);tap(c,7);slotData(c);assert.equal(c.slot_load(),1,id+'/'+pal)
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
const manual=playSweep(brush,44100*6,0,44100*5)
assert(manual.length>18)
assert.equal(manual[0][0],0);brush.input(2,25,0)
const perform=(c,duration,count)=>{
 c.input(2,25,1);assert(c.status(22))
 return playSweep(c,duration+88200,count,duration).map(pair=>pair[1])
}
const quick=perform(panel(),0,4),mid=perform(panel(),24000,0)
assert(mid.length>4&&mid.length<18)
assert.deepEqual(quick,mid.slice(0,4));assert.deepEqual(manual.slice(0,mid.length).map(n=>n[1]),mid)
// Check the physical lamp, musical pitch and both ends of each manual stroke.
// Unlike the greeting, this can travel across all fourteen inner white keys.
const ranges=fs.readFileSync('.build/score.h','utf8').split(/ls_range\[\d+\]\[3\]=\{/)[1]
 .split('};')[0].trim().split('\n').map(line=>line.match(/\d+/g).map(Number))
let strokes=0
for(let id=0;id<titleCount;id++){
 const c=panel(218,startMode(id,0,0,0))
 for(let z=0;z<5;z++){
  if(z)choose(c,0,1)
  const [min,max]=ranges[c.status(29)]
  tap(c,12);tap(c,12)
  for(let oct=-1;oct<=1;oct++){
   if(oct>-1)tap(c,13)
   const pitches=whites.map((_,j)=>(id?43:38)+oct*12+12*Math.floor(j/5)+[0,2,5,7,10][j%5])
   const lo=Math.max(1,pitches.findIndex(k=>k>=min)-1)
   const hi=Math.min(14,pitches.findLastIndex(k=>k<=max)+1)
   const forms=new Set()
   for(let form=0;form<4;form++){
    const keys=[]
    c.input(0,0,form%2?64:-64);c.input(0,0,form%2?64:-64)
    c.input(2,25,1)
    for(let n=0;n<44100*4;n+=512){
     assert(c.status(23))
     const j=pitches.indexOf(c.status(22))
     assert(j>=lo&&j<=hi)
     assert.equal(c.status(1)&whiteMask,1<<whites[j])
     if(keys.at(-1)!==j)keys.push(j)
     c.advance(512)
    }
    const last=c.status(22)
    c.input(2,25,0);c.advance(4410)
    assert.equal(c.status(22),last)
    c.advance(2205)
    assert(!c.status(23)&&!c.status(22)&&!(c.status(1)&whiteMask))
    assert.equal(Math.min(...keys),lo);assert.equal(Math.max(...keys),hi)
    assert(keys.length>hi-lo+5)
    assert(keys.every((j,k)=>!k||Math.abs(j-keys[k-1])===1))
    forms.add(keys.slice(0,4).join(','));strokes++
   }
   assert.equal(forms.size,4)
  }
 }
}
assert.equal(strokes,titleCount*4*3*5)
assert.equal(Math.min(...manual.map(x=>x[1])),40)
assert.equal(Math.max(...manual.map(x=>x[1])),72)
console.log(strokes,'held strokes: pitches and lamps, turns, 40/160 BPM, five instruments, three octaves OK')
const repeat=panel(),shapes=new Set()
for(let i=0;i<4;i++)shapes.add(perform(repeat,80000,0).slice(0,4).join(','))
assert.equal(shapes.size,4)
tap(repeat,11);const unseen=panel();tap(unseen,11);assert.equal(repeat.status(4),unseen.status(4))
repeat.input(2,25,1);repeat.advance(2000);repeat.input(2,0,1)
assert(!repeat.status(23));repeat.input(2,25,0);repeat.input(2,0,0);assert(!repeat.status(22))
console.log('Brush: tap / mid / held',quick.length,mid.length,manual.length,'notes, 4 contours, interruption, independent seed OK')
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
console.log(titleCount*3,'arrangements: eight-note opening, fixed seal, fades, interruptions, instrument labels and levels OK')
// Sample the actual glyph colour and backing pixels in the header.
function luminance(c){
 const l=n=>n<=.04045?n/12.92:((n+.055)/1.055)**2.4
 return .2126*l((c>>11)/31)+.7152*l((c>>5&63)/63)+.0722*l((c&31)/31)
}
for(let id=0;id<titleCount;id++)for(let pal=0;pal<3;pal++)for(let en=0;en<2;en++){
 const frame=lcd(panel(413,startMode(id,pal,0,en)))
 const bg=luminance(frame[0])
 let pixels=0
 for(let y=en?5:16;y<(en?23:34);y++)for(let x=en?168:123;x<(en?232:160);x++){
  if((luminance(frame[240*y+x])+.05)/(bg+.05)>=(id>=14?7:4.5))pixels++
 }
 assert(pixels>18,'unreadable texture label '+[id,pal,en,pixels])
}
console.log('Contrast OK for',titleCount*6,'Chinese and English texture labels')
const imageHashes=new Set()
for(let id=0;id<titleCount;id++){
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
assert.equal(imageHashes.size,titleCount*5)
const watch=panel(), blind=panel()
for (const p of [watch,blind])p.input(1,10,1)
for(let i=0;i<3000;i++){
 if(i===1500)for(const p of [watch,blind]){p.input(1,11,1);p.input(1,11,0)}
 if(i%32===0)lcd(watch)
 const pcm=p=>new Int32Array(p.memory.buffer,p.process_audio(),256)
 assert.deepEqual(pcm(watch),pcm(blind))
}
console.log('80 RGB565 scenes, idle, controls and audio with/without LCD OK')

// LFO changes only ambience. FX opens on key-down and a hold resets the four sends.
{
 const c=panel(123),steps=()=>[47,48,49,50].map(c.status)
 const fx=frames=>{c.input(1,0,1);c.advance(frames);c.input(1,0,0)}
 const original=params(c)
 assert.equal(c.status(51),2)
 for(let i=0;i<4;i++){
  for(let level=0;level<128;level++){
   c.input(7,i,level);assert.equal(c.status(24+i),level)
  }
  c.input(7,i,original[11+i])
 }
 const lights=()=>c.status(0)&9
 assert.equal(lights(),0)
 assert.equal(c.status(33),2)
 c.input(1,3,1);c.advance(30869)
 assert.equal(c.status(12),0);assert.equal(c.status(33),2)
 c.advance(1);c.advance(44100);c.input(1,3,0)
 assert.equal(c.status(33),0);assert.equal(c.status(12),0);assert.equal(lights(),0)
 tap(c,3);assert.equal(c.status(12),1);assert.equal(lights(),8)
 for(const level of [1,2,0,1]){
  c.input(1,3,1);c.advance(30870);c.input(1,3,0)
  assert.equal(c.status(33),level);assert.equal(c.status(12),1)
 }
 assert.equal(c.status(9),0)
 for(const sound of [2,3,0,1]){
  tap(c,3);assert.equal(c.status(12),sound);assert.equal(lights(),sound?8:0)
 }
 c.input(1,0,1);assert.equal(c.status(9),7);assert.equal(lights(),9)
 c.input(1,0,0);assert.equal(c.status(12),1)
 for(let j=0;j<4;j++)c.input(0,3+j,64)
 assert.deepEqual(steps(),[7,7,7,7])
 assert.deepEqual(params(c).slice(7,11),original.slice(7,11))
 fx(30869);assert.deepEqual(steps(),[7,7,7,7])
 for(const sound of [2,3,0,1]){
  tap(c,3);assert.equal(c.status(9),7);assert.equal(lights(),sound?9:1)
  assert.deepEqual(steps(),[7,7,7,7])
 }
 // Preserve both inserted shimmer positions on disk, including bit 7.
 for(const step of [5,6,7]){
  const source=panel(),sink=panel()
  source.input(5,3,step);tap(source,7);tap(source,7)
  slotData(sink).set(slotData(source));assert(sink.slot_load())
  tap(sink,7);tap(sink,12);loadSlot(sink)
  assert.equal(sink.status(50),step)
 }
 tap(c,7);tap(c,7)
 const copy=panel()
 slotData(copy).set(slotData(c).slice());assert(copy.slot_load())
 tap(copy,7);tap(copy,12);loadSlot(copy)
 assert.deepEqual([params(copy),[47,48,49,50].map(copy.status)],[params(c),steps()])
 tap(c,11);assert.deepEqual(steps(),[7,7,7,7])
 c.input(1,0,1);c.input(0,3,-1);c.advance(44100);c.input(1,0,0)
 assert.deepEqual(steps(),[6,7,7,7])
 for(let j=0;j<4;j++)c.input(0,3+j,-64)
 assert.deepEqual(steps(),[1,1,1,1])
 fx(30870);assert.deepEqual(steps(),[0,0,0,0]);assert.equal(c.status(12),1)
 c.input(0,4,1);tap(c,8);tap(c,8);assert.equal(c.status(9),7)
 c.input(0,1,1);assert.deepEqual(steps(),[0,0,0,0])
 c.input(0,3,1);c.input(0,2,1);assert.deepEqual(steps(),[0,0,0,0])
 tap(c,5);assert.equal(c.status(9),0)
 assert.equal(lights(),8)
 tap(c,7);fx(44100);tap(c,3);assert.equal(c.status(9),2);assert.equal(c.status(12),1)
 console.log('LFO ambience, FX page, independent LEDs, recall, safe reset and regeneration OK')
}
