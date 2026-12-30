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
button(11);assert.notEqual(S(4),first);button(4);assert.equal(S(4),first)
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
