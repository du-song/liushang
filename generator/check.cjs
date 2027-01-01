// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
const fs=require('fs'),assert=require('node:assert/strict')
global.AudioWorkletProcessor=class{port={postMessage(){}}}
global.registerProcessor=(_,c)=>global.River=c
require('./player.js')
const opt={module:new WebAssembly.Module(fs.readFileSync('sz.wasm')),source:require('./source.json')}
const out=[new Float32Array(128),new Float32Array(128)]
const scenes=[[[0,1,2,22],72,2,1],[[5,15,18,10],96,4,2],[[4,15,20,10],58,8,8]]
for (const [voices,bpm,offset,ambient] of scenes){
 const p=new River({processorOptions:opt})
 const cfg={offset,lead:0,seed:8436,density:61,variation:35,memory:67,ornament:46,bpm,voices,vol:[78,79,73,71],space:48,ambient,mute:[]}
 const phases=new Set(),roles=new Set(),scored=new Set()
 p.port.postMessage=m=>{
  if(!m.plan)return
  const {events,length,phase,lead}=m.plan
  assert(events.length && length<=32)
  phases.add(phase);roles.add(lead)
  for(const e of events){
   assert(e.a>=0&&e.a<e.b&&e.b<=length)
   scored.add(e.t)
  }
 }
 p.message({type:'init',cfg,run:true})
 let peak=0,sum=0,n=0
 const block=()=>p.process([], [out])
 while(n<44100*120){
  block()
  for(let v of out[0]){peak=Math.max(peak,Math.abs(v));sum+=v*v}
  n+=128
 }
 assert(peak>0.02 && Number.isFinite(sum) && phases.size===4 && scored.size===4)
 console.log({voices,peak,rms:Math.sqrt(sum/n),phrases:p.seq})
 p.message({type:'pin',on:true})
 const pinned=p.current
 for(let j=0;j<3200;j++)block()
 assert.equal(p.current,pinned)
 p.message({type:'run',on:false})
 for(let j=0;j<4000;j++)block()
 assert(out[0].every(v=>Math.abs(v)<.005))
}

// Drive the transport from the bundled test input and compare independent timelines.
{
 const cfg={offset:0,lead:0,live:1,seed:8436,density:61,variation:35,memory:50,ornament:46,bpm:72,voices:scenes[0][0],vol:[78,79,73,71],space:48,ambient:1,mute:[]}
 const p=new River({processorOptions:opt})
 const init=(keep=false)=>p.message({type:'init',cfg,run:true,keep})
 init()
 const step=()=>{p.unit=p.fs*15/cfg.bpm;p.step();p.time+=p.unit;if(p.theme&&!p.cfg.free)p.age+=p.unit}
 const press=k=>p.message({type:'press',track:cfg.live,k})
 const lift=k=>p.message({type:'lift',k})
 const play=()=>{for(const [,,k] of opt.source[0]){press(k);step();lift(k)}}
 const waitReply=()=>{for(let i=0;i<6&&!p.reply;i++)step();assert(p.reply)}
 const locked=p.current
 p.message({type:'pin',on:true})
 play()
 waitReply()
 assert.equal(p.pos,1+(p.grid-1)%locked.length)
 assert.equal(p.current,locked)
 assert.notEqual(p.reply.track,cfg.live)
 const original=structuredClone(p.theme)
 assert.deepEqual(original.map(e=>e.k),opt.source[0].map(e=>e[2]))
 press(original[0].k)
 assert(!p.reply)
 p.message({type:'forget'})
 assert(p.live&&!p.pending&&!p.theme&&!p.reply)
 lift(original[0].k)
 play();waitReply()
 p.message({type:'set',cfg:{...cfg,free:true}})
 const age=p.age
 play();for(let i=0;i<12;i++)step()
 assert(!p.pending&&!p.reply&&p.age===age)
 assert.deepEqual(p.theme,original)
 p.message({type:'set',cfg})
 init(true)
 assert.deepEqual(p.theme,original)
 assert(!p.fixed)
 step();assert(p.reply)
 p.message({type:'pin',on:true})
 assert(p.reply)
 play();waitReply()
 p.message({type:'pin',on:false})
 for(const [memory,seconds] of [[0,45],[50,90],[100,150]]){
  p.message({type:'set',cfg:{...cfg,memory}})
  assert.equal(p.memorySpan(),p.fs*seconds)
  p.message({type:'pin',on:true})
  let passes=p.passes
  while(p.age<p.memorySpan())step()
  assert(p.passes>passes)
  passes=p.passes
  for(let i=0;i<75;i++)step()
  assert.equal(p.passes,passes)
  assert.deepEqual(p.theme,original)
 }
 p.message({type:'pin',on:false})
 let returned=false
 p.port.postMessage=m=>{if(m.answer?.kind==='return')returned=true}
 for(let i=0;i<300&&!returned;i++)step()
 assert(returned)
 init()
 assert(!p.theme&&!p.reply&&!p.pending)
 console.log('Independent clocks, interruption, memory, free play, loop with replies, return and regeneration passed')
}

// Exercise all public-domain readings without depending on the UI clock.
for(const origin of [1,2,3]){
 const p=new River({processorOptions:opt})
 const c={origin,offset:0,lead:0,first:0,live:1,seed:246,density:40,variation:35,memory:50,ornament:46,bpm:72,voices:scenes[0][0],vol:[78,79,73,71],space:48,ambient:0,mute:[]}
 const notes=River.reading(origin)
 const init=state=>p.message({type:'init',cfg:{...c,fidelity:100,...state},run:true})
 for(const fidelity of [0,1,40,70,100]){
  init({fidelity})
  let quotes=0
  for(let j=0;j<100;j++){
   const q=p.current
   if(q.subject){
    assert.equal(q.subject,origin)
    assert.equal(!!q.origin,fidelity===100)
    assert.equal(q.turn,quotes%[0,3,2,4][origin])
    assert.deepEqual(q.events.filter(e=>e.t===q.lead).map(e=>[e.k%12,e.b-e.a]),River.model({...c,fidelity},opt.source,quotes).map(([k,t])=>[k%12,t]))
    assert(q.events.every(e=>e.a>=0&&e.b<=q.length&&e.a<e.b))
    quotes++
   }
   p.next()
  }
  assert.equal(quotes,fidelity)
 }
 init({mute:[true],free:true,density:94})
 for(let i=0;i<14;i++){
  assert(p.current.events.every(e=>e.t>=2))
  assert.equal(p.current.events.filter(e=>!e.role).length,notes.length)
  assert(p.current.events.some(e=>e.role==='answer'))
  p.next()
 }
 for(let first=0;first<4;first++){
  init({first})
  let peak=0
  for(let j=0;j<1000;j++){
   p.process([], [out])
   for(const x of out[0])peak=Math.max(peak,Math.abs(x))
  }
  assert(peak>.001&&Number.isFinite(peak))
 }
 assert.deepEqual(notes,River.reading(origin))
 console.log('Score',origin,'passed pitch, retention rate, voice handoff, mute, free play and signal tests')
}

// Phrase-local technique selection. Use the existing score and performance.
{
 const p=new River({processorOptions:opt})
 const defaults={offset:0,lead:0,live:2,seed:0,density:61,variation:35,memory:67,ornament:80,bpm:72,voices:[0,1,2,22],vol:[78,79,73,71],space:48,ambient:0,mute:[]}
 const init=(c={},plan=null)=>p.message({type:'init',cfg:{...defaults,...c},plan,run:true})
 const playBlock=()=>p.process([], [out])
 const enabled=new Set()
 let phrases=0,plain=0,techniques=0,events=0
 for(const [t,instruments] of [[0,[0,4,5,6,11]],[1,[1,15,18,2]],[2,[2,18,20,0]],[3,[22,6,11,10,12]]]){
  for(const z of instruments){
   const voices=defaults.voices.slice();voices[t]=z
   for(const origin of [0,1,2,3])for(const bpm of [44,72,96,132]){
    init({voices,bpm,origin,lead:t,first:t,fidelity:100,ornament:100})
    for(let i=0;i<16;i++){
     const q=p.current,c=p.cfg,f=p.focus
     const snapshot=JSON.stringify(q)
     assert.equal(River.focus(q,{...c,ornament:0}),null)
     assert.deepEqual(River.focus(structuredClone(q),c),f)
     assert.equal(JSON.stringify(q),snapshot)
     phrases++;events+=q.events.length
     if(f){
      enabled.add(f.name);techniques++
      const line=q.events.filter(e=>e.t===f.t)
      const idx=line.findIndex(e=>e.a===f.a)
      const e=line[idx],prev=line[idx-1],z=voices[f.t]
      assert.equal(f.t,q.lead)
      assert(e && f.b===e.b && z!==12 && f.peak<=127 && f.peak>0)
      const ms=(e.b-e.a)*15000/c.bpm
      assert(ms>=205)
      if(f.shape==='roll')assert([0,5,6,11].includes(z)&&ms>=920&&e.b-e.a>=4&&q.phase!==3&&i%2===0)
      if(f.name==='滑音')assert([1,14,15,17].includes(z)&&prev.b===e.a&&[2,3].includes(e.k-prev.k)&&q.phase!==3)
      if(f.name==='气震音')assert(f.knob===1&&ms>=450)
      if(f.name==='泛音')assert([1,3].includes(origin)&&[0,4,10].includes(z))
      if(f.name==='轻弹')assert(e.k===prev.k&&prev.b===e.a)
     }else plain++
     p.next()
    }
   }
  }
 }
 assert(plain>phrases*.25&&techniques>0)
 assert.deepEqual(enabled,new Set(['轮指','摇指','轮音','气震音','揉弦','泛音','滑音','吟猱','轻弹']))
 console.log({phrases,plain,techniques,events,types:[...enabled]})
 // Render the same material with and without each gesture. Initial silence,
 // delayed modulation, clean manual takeover, and silent bypass are distinct.
 const render=(cfg,plan,plain)=>{
  const w=new River({processorOptions:opt})
  w.message({type:'init',cfg:{...defaults,...cfg,...(plain?{ornament:0}:{})},plan,run:true})
  const frames=[]
  for(let i=0;i<Math.ceil((plan.length*15/w.cfg.bpm)*44100/128);i++){
   w.process([],[out]);frames.push(...out[0])
   if(plain)assert(!w.gesture)
  }
  return frames
 }
 const heard=new Set()
 for(const [t,z,origin] of [[0,0,1],[0,0,0],[0,5,0],[0,11,0],[0,4,0],[1,1,0],[1,1,1],[1,15,1],[1,15,0],[2,2,0],[0,5,2]]){
  const voices=defaults.voices.slice();voices[t]=z
  const cfg={voices,origin,first:t,lead:t,fidelity:100}
  init(cfg)
  assert(p.focus)
  const f=p.focus
  const a=render(cfg,p.current,false),b=render(cfg,p.current,true)
  const change=a.findIndex((v,i)=>Math.abs(v-b[i])>.00002)
  assert(change>=0,f.name+' should change the audio')
  assert(change>=f.a*15*44100/defaults.bpm-128)
  if(f.shape==='swell')assert(change>=(f.a+.18*(f.b-f.a))*15*44100/defaults.bpm-128)
  heard.add(f.name)
 }
 assert.deepEqual(heard,enabled)
 init({origin:1})
 for(let i=0;i<4200&&!p.gesture;i++)playBlock()
 assert(p.gesture)
 p.message({type:'set',cfg:{...p.cfg,ornament:0}})
 assert(!p.gesture)
 init({origin:1})
 for(let i=0;i<4200&&!p.gesture;i++)playBlock()
 assert(p.gesture)
 p.message({type:'press',track:0,k:p.current.events[0].k})
 assert(!p.gesture && p.live)
 p.message({type:'run',on:false})
 assert(!p.gesture && !p.live)
 console.log('Technique bypass, rendered differences, attack timing and manual takeover passed')
}

// Independently exercise every texture, quotation mix, scene and tempo.
{
 const p=new River({processorOptions:opt})
 const defaults=[[61,35,46,67],[78,68,65,41],[36,27,32,82]]
 let checked=0,longest=0
 for(const [scene,[voices]] of scenes.entries())
 for(const weave of [0,1,2,3])for(const origin of [0,1,2,3])
 for(const bpm of [44,58,72,96,132])for(const seed of [0,19,804]){
  const [density,variation,ornament,memory]=defaults[scene]
  const cfg={scene,weave,origin,lead:0,offset:seed%11,seed,first:0,live:2,
   bpm,density,variation,ornament,memory,voices,vol:[78,79,73,71],mute:[],
   ambient:0,space:48,fidelity:70}
  p.message({type:'init',cfg,run:true})
  for(let i=0;i<16;i++){
   const q=p.current,line=q.events.filter(e=>e.t===q.lead)
   assert(line.length&&q.events.some(e=>e.role))
   assert.deepEqual(p.arrange(q),q)
   assert.equal(q.pulse.length,q.length)
   assert(Math.abs(q.pulse.reduce((a,b)=>a+b)-q.length)<1e-8)
   assert(q.pulse.every(x=>x>.8&&x<1.2))
   const pcs=new Set(line.map(e=>e.k%12))
   if(origin)assert([...pcs].every(k=>[0,2,5,7,9].includes(k)))
   for(let t=0;t<4;t++){
    let end=0
    for(const e of q.events.filter(e=>e.t===t).sort((a,b)=>a.a-b.a)){
     assert(e.a>=end&&e.a<e.b&&e.b<=q.length&&pcs.has(e.k%12))
     assert(e.v>0&&e.v<128&&e.k>0&&e.k<128)
     end=e.b
    }
   }
   let rest=0
   for(let a=0;a<q.length;a++){
    rest=q.events.some(e=>e.a<=a&&e.b>a)?0:rest+1
    longest=Math.max(longest,rest)
   }
   if(q.origin){
    assert(q.events.some(e=>e.role==='answer'&&e.b>line.at(-1).b))
    assert.deepEqual(line.map(e=>e.k%12),River.reading(q.origin).map(k=>k%12))
   }
   checked++
   p.next()
  }
 }
 assert(longest<=3,'Longest full-ensemble rest '+longest)
 const {cfg,current}=p
 p.message({type:'pin',on:true})
 const original=current.events.filter(e=>!e.role)
 for(const weave of [1,2,3,0]){
  p.message({type:'set',cfg:{...cfg,weave}})
  assert.deepEqual(p.current.events.filter(e=>!e.role),original)
  assert(p.fixed===p.current)
 }
 p.message({type:'init',cfg:{...cfg,density:0},run:true})
 assert(p.current.events.every(e=>e.t===p.current.lead))
 console.log({arrangements:checked,longestRestInSteps:longest})
}

// Finite scores. Verify independently addressed phrases and the audible arc.
{
 const p=new River({processorOptions:opt})
 const defaults=[[61,35,46,67],[78,68,65,41],[36,27,32,82]]
 let checked=0
 for(const [scene,[voices,bpm,offset]] of scenes.entries()){
  const [density,variation,ornament,memory]=defaults[scene]
  const cfg={song:true,scene,weave:scene+1,origin:scene+1,lead:0,offset,seed:8436,first:0,live:2,
   bpm,density,variation,ornament,memory,voices,vol:[78,79,73,71],mute:[],
   ambient:0,space:48,fidelity:70}
  for(const z of [22,6,10,11,12])for(const origin of [0,1,2,3])for(let i=0;i<11;i++){
   const c={...cfg,voices:[...voices.slice(0,3),z],origin,offset:i,seed:i*2402521,fidelity:[0,50,100][i%3]}
   p.message({type:'init',cfg:c,run:true})
   const lines=[],count=[0,0,0,0,0],span=count.slice()
   for(let j=0;j<30;j++){
    const q=p.current,sec=q.story.section
    assert.deepEqual(q,p.compose(j))
    assert.equal(q.serial,j)
    assert(q.lead!==3)
    const melody=q.events.filter(e=>e.t===q.lead).map(({a,b,k})=>[a,b,k])
    assert.notDeepEqual(melody,lines.at(-1))
    lines.push(melody)
    count[sec]+=q.events.length;span[sec]+=q.length
    if(z===12)assert(q.events.filter(e=>e.t===3).every(e=>e.role==='bell'))
    if([0,29].includes(j))assert(q.events.every(e=>!e.role))
    for(let t=0;t<4;t++){
     let end=0
     for(const e of q.events.filter(e=>e.t===t).sort((a,b)=>a.a-b.a)){
      assert(e.a>=end&&e.a<e.b&&e.b<=q.length)
      assert(e.v>0&&e.v<128&&e.k>=40&&e.k<=96)
      assert((origin?[0,2,5,7,9]:[0,2,4,7,9]).includes(e.k%12))
      end=e.b
     }
    }
    if(j<29)p.next()
    checked++
   }
   assert.deepEqual(lines[3],lines[24])
   if(origin&&c.fidelity)assert.deepEqual(lines[3].map(([a,b,k])=>[k,b-a]),River.model(c,opt.source))
   assert(count[3]/span[3]>count[0]/span[0]&&count[3]/span[3]>count[4]/span[4])
   p.message({type:'init',cfg:c,at:24,run:false})
   assert.equal(p.current.serial,24)
   p.message({type:'set',cfg:{...c,density:0}})
   assert(p.current.events.every(e=>!e.role))
  }
  let ended=0,peak=0,n=0
  p.port.postMessage=m=>{if(m.ended)ended++}
  p.message({type:'init',cfg,run:true})
  const sums=Array(5).fill(0),frames=sums.slice()
  while(p.running&&n<44100*400){
   p.process([],[out]);n+=128
   const section=p.current.story.section
   frames[section]+=128
   for(const v of out[0]){sums[section]+=v*v;peak=Math.max(peak,Math.abs(v))}
  }
  assert.equal(ended,1)
  assert(!p.running&&p.current.serial===29&&!p.held.some(Boolean))
  assert(Math.abs(n-44100*15*p.current.story.total/bpm)<260)
  const rms=sums.map((v,i)=>Math.sqrt(v/frames[i]))
  console.log({scene,seconds:n/44100,rms,peak})
  assert(rms.every(x=>Number.isFinite(x)&&x>.0001))
 }
 console.log('Piece phrases checked',checked)
}

// Size and colour are independent. Exercise optional parts, reservations,
// exact meter and straight quarter-note placement across uneven phrases.
{
 const p=new River({processorOptions:opt})
 const sets=[[5,1,2,22],[4,53,18,12],[5,52,53,27]]
 const base={seed:812,lead:2,offset:3,first:0,bpm:112,density:63,variation:40,ornament:52,
  memory:66,vol:[72,75,68,74],space:30,ambient:0,mute:[],fidelity:100}
 let checked=0
 for(const [palette,voices] of sets.entries())for(const size of [2,3,4])
 for(const song of [false,true])for(let origin=0;origin<=15;origin++)
 for(const free of [false,true])for(const weave of [0,1,2,3]){
  const cfg={...base,song,size,palette,voices,origin,live:size-1,free,weave}
  p.message({type:'init',cfg,run:true})
  let tick=0
  for(let i=0;i<(song?30:10);i++){
   const q=p.current,notes=q.events.filter(e=>!e.role)
   assert.equal(q.story?.start??q.offset,tick)
   assert(q.lead<size&&River.melodic(cfg,q.lead))
   if(palette===2)assert(q.pulse.every(x=>x===1))
   if(q.origin){
    assert.deepEqual(notes.map(e=>e.k%12),River.reading(origin).map(k=>k%12))
    assert.deepEqual(notes.map(e=>e.b-e.a),River.meter(origin))
   }
   const ends=[0,0,0,0]
   for(const e of q.events.slice().sort((a,b)=>a.a-b.a)){
    assert(e.t<size&&(!free||e.t!==cfg.live))
    assert(Number.isInteger(e.k)&&e.k>20&&e.k<110)
    assert(e.v>0&&e.v<=127)
    assert(e.a>=ends[e.t]&&e.a<e.b&&e.b<=q.length)
    ends[e.t]=e.b
    if(e.role==='drum'){
     if(origin===10)assert([0,4,8,12,13].includes((tick+e.a)%14))
     else if(origin===13&&song)assert([0,4,7].includes((tick+e.a)%8))
     else assert.equal((tick+e.a)%4,0)
    }
    if(River.bed(cfg,e.t))assert.equal(e.role,River.bed(cfg,e.t))
   }
   tick+=q.length;checked++
   if(i<29)p.next()
  }
 }
 console.log('Motif, size, palette and grid checks',checked)
 // A continuous note crosses phrase boundaries without re-attacking.
 // Render the full score, monitor actual PCM and check the final release.
 for(const [palette,voices] of [[1,[4,53,18,12]],[1,[4,35,18,12]],[2,[5,52,53,27]]]){
  const r=new River({processorOptions:opt}),size=palette===1?2:4
  const cfg={...base,palette,size,song:true,voices,origin:palette===1?5:6}
  let starts=0,kicks=0,frames=0,peak=0,sq=0
  const play=r.perform.bind(r)
  r.perform=(e,end)=>{
   assert(e.t<size)
   if(e.role==='drone')starts++
   if(e.role==='drum'){
    assert(Math.abs(r.time-r.grid*44100*15/cfg.bpm)<129)
    assert.equal(r.grid%4,0);kicks++
   }
   play(e,end)
  }
  r.message({type:'init',cfg,run:true})
  const total=r.current.story.total*44100*15/cfg.bpm
  while(r.running&&frames<=total+256){
   r.process([],[out])
   for(const v of out[0]){peak=Math.max(peak,Math.abs(v));sq+=v*v}
   frames+=128
  }
  assert.equal(starts,1)
  if(palette===2)assert(kicks>60)
  assert(peak<1&&sq/frames>.0001&&!r.running&&!r.held.some(Boolean))
  console.log({palette,voices,starts,kicks,peak,rms:Math.sqrt(sq/frames)})
  r.message({type:'init',cfg,run:true})
  r.process([],[out]);r.message({type:'run',on:false})
  assert(!r.held.some(Boolean))
  r.message({type:'run',on:true})
  for(let i=0;i<100;i++)r.process([],[out])
  assert.equal(starts,3)
  r.message({type:'set',cfg:{...cfg,mute:[false,true,true,true]}})
  assert(!r.held.some(e=>e?.drone))
 }
}

// The Xun leaves time to inhale, even when a single phrase is pinned.
// Check both supporting chairs, the ordinary wind chair and the actual gate.
{
 const base={seed:76,offset:3,lead:0,scene:2,live:0,variation:37,memory:50,density:50,
  vol:[72,70,62,58],space:0,ambient:0,mute:[],ornament:45,bpm:58,fidelity:100}
 const r=new River({processorOptions:opt})
 let checked=0
 for(const palette of [1,2])for(const song of [true,false])for(const bpm of [44,58,112,132]){
  for(let origin=0;origin<=15;origin++){
   const voices=palette===1?[4,20,18,12]:[5,52,20,27]
   const cfg={...base,palette,song,origin,bpm,size:palette+1,voices}
   r.message({type:'init',cfg,run:true})
   for(let j=0;j<30;j++){
    const q=r.current,wind=q.events.filter(e=>e.t===palette)
    assert.equal(wind.length===0,song&&palette===2&&origin===10&&[0,17,23,28,29].includes(j))
    let last=-1
    for(const e of wind){
     assert(e.breath&&e.role==='drone'&&e.a>last&&e.b>e.a&&e.b<q.length)
     assert([41,43,48].includes(e.k))
     assert((e.b-e.a)*15/bpm<8.2)
     last=e.b
    }
    checked++
    if(j!==29)r.next()
   }
  }
 }
 const cfg={...base,palette:1,origin:3,song:true,voices:[4,20,18,12],size:2}
 r.message({type:'init',cfg,run:true})
 r.message({type:'pin',on:true})
 const plan=r.current,wind=plan.events.find(e=>e.breath)
 r.s.volume(0,0)
 let starts=0,sounding=false,quiet=0,peak=0,levels=new Set()
 while(r.grid<=plan.length*3){
  r.process([],[out])
  if(r.held[1]){
   if(!sounding)starts++
   levels.add(r.held[1].level)
  }
  sounding=!!r.held[1]
  const power=Math.max(...out[0].map(Math.abs))
  if(!sounding&&r.grid>wind.b&&power<.001)quiet++
  peak=Math.max(peak,power)
 }
 assert(starts===3&&quiet>0&&peak>.015&&levels.size>35)
 r.message({type:'set',cfg:{...cfg,voices:[4,53,18,12]}})
 assert(r.fixed.events.some(e=>e.role==='drone'&&!e.breath&&e.b===plan.length))
 r.message({type:'set',cfg})
 assert.deepEqual(r.fixed,plan)
 r.message({type:'init',cfg:{...cfg,voices:[4,15,20,10],palette:0,first:2,size:4},at:3,run:true})
 assert(r.current.lead===2&&!r.current.events.some(e=>e.breath))
 console.log('Xun checks',{checked,starts,peak,quiet})
}

// Supporting instruments have different articulation and gate lifetimes.
{
 const base={seed:8436,offset:3,lead:0,scene:2,live:0,variation:37,memory:50,density:61,
  vol:[72,70,62,58],space:0,ambient:0,mute:[],ornament:45,bpm:58,fidelity:70}
 const r=new River({processorOptions:opt})
 let checked=0
 const contacts=new Set()
 for(const palette of [1,2])for(const size of [2,3,4])for(const z of [39,41,33]){
  if(palette===2&&z!==33&&size===2)continue
  const t=z===33?1:palette
  const voices=palette===1?[4,z,18,12]:[5,33,z===33?53:z,27]
  for(const song of [false,true])for(const bpm of [44,58,112,132])for(const origin of [0,3,5,6]){
   r.message({type:'init',cfg:{...base,palette,song,size,bpm,origin,voices},run:true})
   for(let j=0;j<30;j++){
    const q=r.current,line=q.events.filter(e=>e.t===t)
    assert(q.events.every(e=>e.t<size))
    if(z!==33||palette===1)assert(line.length&&line[0].a===0)
    let last=0
    for(const e of line){
     assert(e.a>=last&&e.b>e.a&&e.b<=q.length&&e.v>0&&e.v<=127)
     assert([0,7,9,12].includes(e.k-(origin?41:36)))
     if(z===33){
      assert(e.pluck&&!e.bow)
      if(palette===2&&(!song||j!==29))assert([0,3,5,6,8,10,11,13,14].includes(((q.story?.start??q.offset)+e.a)%16))
     }else if(z===41)assert(line.length===1&&!e.bow)
     else{
      assert(e.bow&&last===e.a)
      contacts.add(e.contact)
     }
     last=e.b
    }
    if(song&&j===29)assert(line.at(-1).k===(origin?41:36))
    if(j!==29)r.next()
    checked++
   }
  }
 }
 assert(contacts.has(48)&&contacts.has(0))
 console.log('Bass arrangement checks',checked)
 for(const [palette,z] of [[1,39],[1,41],[1,33],[2,33]]){
  const cfg={...base,palette,song:true,size:2,bpm:palette===1?58:112,
   origin:palette===1?5:6,voices:palette===1?[4,z,18,12]:[5,z,53,27]}
  const p=new River({processorOptions:opt}),play=p.perform.bind(p)
  let starts=0,peak=0
  const pressure=new Set()
  p.perform=(e,end)=>{if(e.t===1)starts++;play(e,end)}
  p.message({type:'init',cfg,run:true})
  p.s.volume(0,0)
  for(let n=0;n<44100*20;n+=128){
   p.process([],[out])
   const h=p.held[1]
   if(h?.bow)pressure.add(h.pressure)
   for(const v of out[0])peak=Math.max(peak,Math.abs(v))
  }
  assert(z===41?starts===1:starts>=3)
  if(z===39)assert(pressure.size>20)
  assert(peak>.01&&peak<1)
  p.message({type:'run',on:false})
  assert(!p.held.some(Boolean))
  console.log('Bass render',{palette,z,starts,peak})
 }
}

// The distant return retains the theme. A short answer in the prelude
// grows into the development and slows down after the return.
{
 const p=new River({processorOptions:opt})
 const base={song:true,size:3,palette:0,scene:2,weave:3,offset:2,lead:0,first:0,bpm:58,
  density:64,variation:0,ornament:46,memory:67,vol:[72,76,67,65],space:50,ambient:0,
  voices:[4,1,18,12],mute:[],fidelity:100}
 const lead=q=>q.events.filter(e=>!e.role)
 const shape=q=>lead(q).slice(0,3).map(e=>e.k-lead(q)[0].k)
 const beats=q=>lead(q).slice(0,3).map(e=>e.b-e.a)
 let handoffs=0,distinct=0
 for(let origin=1;origin<=15;origin++){
  const middles=new Set()
  for(let i=0;i<24;i++){
   const cfg={...base,origin,seed:Math.imul(i,18228719)>>>0}
   p.message({type:'init',cfg,run:true})
   const score=p.score.map((_,j)=>p.compose(j))
   if(origin===11){
    assert.equal(score.filter(q=>q.story.title==='回转').length,9)
    assert(score.filter(q=>q.story.title==='回转').every(q=>lead(q).at(-1).k%12===lead(score[3])[0].k%12))
   }else if(origin===12){
    assert.deepEqual(lead(score[3]).map(e=>[e.k%12,e.a]),lead(score[13]).map(e=>[e.k%12,e.a]))
   }else if(origin===14){
    const landings=[8,17,23,28].map(j=>lead(score[j]))
    for(const line of landings)assert.deepEqual(line.slice(-3).map(e=>e.k%12),[0,7,5])
    assert.equal(new Set(landings.map(l=>l.slice(-3).map(e=>e.b-e.a).join())).size,4)
   }else if(origin===15){
    assert.equal(new Set([4,5,6,8].map(j=>beats(score[j]).join())).size,4)
    assert(lead(score[21]).length>lead(score[17]).length)
   }else{
    assert.deepEqual(shape(score[1]),shape(score[9]))
    assert.deepEqual(beats(score[1]),beats(score[9]))
    assert.deepEqual(shape(score[1]),shape(score[26]))
    assert(beats(score[26]).every((d,n)=>d>beats(score[1])[n]))
   }
   middles.add(JSON.stringify(score.slice(9,18).map(q=>lead(q).map(e=>[e.a,e.k]))))
   for(const [j,q] of score.entries()){
    if(j<29)assert.equal(River.tension(q,q.length),River.tension(score[j+1]))
    for(const e of q.events.filter(e=>e.role==='cue')){
     const next=score[j+1]
     assert(e.t===next.lead&&lead(next).slice(0,2).some(x=>x.k%12===e.k%12))
     handoffs++
    }
   }
   for(const at of [9,21,24]){
    p.message({type:'init',cfg,run:false,at})
    assert.deepEqual(p.current,score[at])
   }
   p.message({type:'init',cfg:{...cfg,variation:100},run:false})
   assert.deepEqual(lead(p.compose(3)),lead(score[3]))
   assert.deepEqual(lead(p.compose(24)),lead(score[24]))
  }
  assert(middles.size>=10)
  distinct+=middles.size
 }
 assert(handoffs>144)
 console.log('Thematic development',{distinct,handoffs})
}

// Borrowed Echoes. Compare melodic behaviour independently of the UI.
{
 const p=new River({processorOptions:opt})
 const base={seed:427,offset:2,lead:0,scene:0,first:0,variation:35,memory:67,
  density:65,bpm:72,voices:[4,1,18,12],vol:[72,76,67,65],mute:[],ornament:30,space:42,ambient:0}
 const shape=keys=>keys.slice(1).map((k,i)=>Math.sign(k-keys[i]))
 const line=q=>q.events.filter(e=>!e.role).map(e=>[e.k,e.b-e.a])
 let checked=0,free
 for(let origin=1;origin<=15;origin++){
  const ref=River.reading(origin),meter=River.meter(origin)
  for(const fidelity of [0,1,25,50,70,75,99,100]){
   const cfg={...base,origin,fidelity,song:true}
   p.message({type:'init',cfg,run:true})
   const score=p.score.map((s,i)=>p.compose(i))
   const theme=line(score[3])
   assert.deepEqual(theme,line(score[24]))
   assert.equal(!!score[3].origin,fidelity===100)
   if(!fidelity){
    free??=score
    assert.deepEqual(score,free)
   }else{
    if(fidelity===100)assert.deepEqual(theme,ref.map((k,i)=>[k,meter[i]]))
    if(fidelity===75){
     assert.equal(theme.filter(([k],j)=>k===ref[j]).length,ref.length/2)
     assert.notDeepEqual(theme.map(e=>e[1]),meter)
    }
    if(fidelity===50)assert.deepEqual(shape(theme.map(e=>e[0])),shape(ref))
    if(origin===1){
     const second=line(score[13])
     const shift=second[0][0]-theme[0][0]
     assert([0,12].includes(shift))
     assert.deepEqual(second,theme.map(([k,t])=>[k+shift,t]))
    }
    if(origin===2)for(const j of [6,12,16,19,21]){
     assert.notEqual(score[j].lead,score[j-1].lead)
     assert.equal(line(score[j])[0][0]%12,line(score[j-1]).at(-1)[0]%12)
    }
    if(origin===3)assert(score.some(q=>q.events.some(e=>e.role==='flight')))
    if(origin===4)assert(score.every(q=>q.events.every(e=>e.role!=='tutti')))
    if(origin===5)assert.equal(line(score[13])[0][0]%12,line(score[13]).at(-1)[0]%12)
    if(origin===6)assert(line(score[15])[1][1]>line(score[20])[1][1])
    if(origin===7){
     const n=[4,10,15,18,22].map(j=>line(score[j]).length)
     assert(n.slice(1).every((count,i)=>count>n[i]))
    }
    if(origin===8)assert.deepEqual(line(score[4]).slice(0,3).map(x=>x[1]).sort(),[2,3,3])
    if(origin===9)assert(score.some(q=>q.events.some(e=>e.role==='mist')))
   }
   p.message({type:'init',cfg:{...cfg,song:false},run:true})
   let hits=0
   for(let j=0;j<100;j++){
    const q=p.current
    if(q.subject)hits++
    assert.equal(!!q.origin,fidelity===100)
    assert(q.events.every(e=>Number.isInteger(e.k)&&e.k>=40&&e.k<=96&&e.a>=0&&e.a<e.b&&e.b<=q.length))
    assert(Math.abs(q.pulse.reduce((a,b)=>a+b)-q.length)<1e-8)
    p.next()
    checked++
   }
   assert.equal(hits,fidelity)
  }
 }
 console.log('Fifteen titles, subject development and Flow phrases',checked)
}

// Song presets, spotlight gestures, and the one-player route use the same
// planner as the audio worklet. Keep all four underlying slots valid.
{
 const p=new River({processorOptions:opt})
 const base={seed:427,offset:2,lead:0,scene:0,memory:67,fidelity:70,mute:[],ambient:0,live:0,song:true}
 let checked=0
 for(let origin=1;origin<=15;origin++){
  const stock=River.preset(origin),cfg={...base,origin,...stock}
  assert.equal(stock.size,[0,2,2,3,2,2,3,4,4,3,4,4,2,4,4,4][origin])
  assert.equal(stock.bpm,[0,66,80,62,68,54,60,80,108,56,92,52,64,118,72,84][origin])
  assert.equal(stock.palette,[8,10,13,15].includes(origin)?2:[5,9,11].includes(origin)?1:0)
  assert.equal(stock.voices[stock.first],[0,4,6,0,4,4,15,0,5,4,4,4,4,5,5,4][origin])
  for(let i=0;i<40;i++){
   const c={...cfg,offset:i%11,seed:Math.imul(i+1,2758881)>>>0}
   p.message({type:'init',cfg:c,run:true})
   for(let j=0;j<30;j++){
    const q=p.compose(j),g=River.focus(q,c)
    if([1,3].includes(origin)&&[3,24].includes(j))assert.equal(g?.name,'泛音')
    if(origin===2&&q.story.title==='渔问')assert.notEqual(g?.name,'揉弦')
    if(origin===4&&j===29)assert(!g)
    if(origin===5&&g)assert.equal(q.story.title,'悬月')
    if(origin===6&&j===0)assert.equal(q.lead,1)
    if(origin===7){
     if([17,23].includes(j))assert.equal(g?.name,'摇指')
     assert(q.events.filter(e=>e.t===3).length<=1)
    }
    if(origin===8&&q.story.title==='回稳')assert(!g)
    if(origin===9){
     if(j>=28)assert(q.events.every(e=>e.role!=='drone'))
     if(g?.name==='气震音')assert.equal(g.shape,'late')
    }
   }
  }
  for(const palette of [0,1,2])for(const size of [1,2,3,4])
  for(const song of [true,false])for(const fidelity of [0,25,50,70,100]){
   const c={...base,origin,song,fidelity,...River.preset(origin,palette,size)}
   p.message({type:'init',cfg:c,run:true})
   for(let j=0;j<30;j++){
    const q=p.current
    assert(q.events.length&&q.lead<size)
    if(size===1)assert(q.events.every(e=>e.t===0&&!e.role))
    for(const e of q.events)assert(e.t<size&&e.a>=0&&e.b>e.a&&e.b<=q.length&&e.v>0&&e.v<128&&Number.isInteger(e.k))
    if(p.focus)assert(p.focus.t<size&&p.focus.peak>0&&p.focus.peak<=127)
    if(j!==29)p.next()
    checked++
   }
  }
 }
 console.log('Presets, featured gestures, solo and ensemble plans',checked)
}

// Compare successive titles over the same seed set used for listening.
{
 const p=new River({processorOptions:opt})
 const line=q=>q.events.filter(e=>!e.role)
 const shape=q=>line(q).map(e=>[e.a,e.b,e.k])
 let jumps=0,offbeats=0,checks=0
 for(let origin=1;origin<=15;origin++)for(let n=0;n<100;n++){
  const cfg={song:true,scene:0,origin,offset:n%11,seed:Math.imul(n+1,2758881)>>>0,
   fidelity:70,memory:67,ambient:0,mute:[],...River.preset(origin)}
  cfg.lead=cfg.first
  p.message({type:'init',cfg,run:true})
  const score=p.score.map((_,j)=>p.compose(j))
  assert.deepEqual(shape(score[3]),shape(score[24]))
  for(const [i,q] of score.entries()){
   if(i)assert.notDeepEqual(shape(q),shape(score[i-1]))
   for(const e of q.events){
    if(River.bed(cfg,e.t))continue
    const [lo,hi]=River.range(cfg.voices[e.t])
    assert(Number.isInteger(e.k)&&lo<=e.k&&e.k<=hi)
   }
   if(origin===6&&i===21)assert.equal(cfg.voices[q.lead],15)
   if(origin===7&&i&&Math.abs(line(q)[0].k-line(score[i-1]).at(-1).k)>=12)jumps++
   if(origin===8){
    assert.deepEqual(cfg.voices,[5,52,53,27])
    for(const e of q.events)if(e.role==='reed'){
     assert(!line(q).some(x=>x.a===e.a))
     offbeats++
    }
    if(i===21)assert(!q.events.some(e=>['reed','drum'].includes(e.role)))
    if(i===22)assert(q.events.some(e=>e.role==='drum'))
   }
   if(origin===10){
    assert.deepEqual(cfg.voices,[4,33,39,42])
    assert.equal(q.length%14,0)
    if([17,23,28,29].includes(i))assert(q.events.every(e=>!e.role))
    if(i===21)assert(q.events.some(e=>e.role==='drum')&&!q.events.some(e=>e.role==='reed'))
    if(i===3)assert.equal(line(q)[0].k,line(q)[1].k)
    const ends=[0,0,0,0]
    for(const e of q.events){
     assert(e.a>=ends[e.t]&&e.b>e.a&&e.b<=q.length)
     ends[e.t]=e.b
    }
   }
   if(origin===13){
    assert.equal(q.length%8,0)
    if([0,17,23,28,29].includes(i))assert(!q.events.some(e=>e.role==='drum'))
   }
   if(origin===11)assert.equal(q.events.some(e=>e.t===3),[2,8,14,22,28].includes(i))
   if(origin===9&&i===23){
    assert.equal(cfg.voices[q.lead],18)
    assert(line(q).length<line(score[i-1]).length)
   }
   checks++
  }
 }
 assert(jumps<350&&offbeats>4000)
 console.log('Default arrangements',{checks,jumps,offbeats})
 // Revoice an active loop. The register follows the patch without
 // replacing the rhythm or breaking the loop.
 const cfg={...p.cfg,origin:7,...River.preset(7)}
 p.message({type:'init',cfg,at:21,run:true})
 p.message({type:'pin',on:true})
 const old=shape(p.current)
 const changed={...cfg,voices:[0,1,20,11],ornament:0}
 p.message({type:'set',cfg:changed})
 assert.equal(p.fixed,p.current)
 assert.equal(p.focus,null)
 const now=shape(p.current)
 assert(now.every(([a,b,k],j)=>k<=67&&a===old[j][0]&&b===old[j][1]&&k%12===old[j][2]%12))
 p.message({type:'set',cfg:{...changed,ornament:40}})
 assert.deepEqual(shape(p.current),now)
}
// With the ensemble muted, only an explicitly selected ambience may be heard.
{
 const p=new River({processorOptions:opt})
 const cfg={offset:0,lead:0,seed:8436,density:61,variation:35,memory:67,ornament:46,bpm:72,voices:scenes[0][0],vol:[78,79,73,71],space:48,ambient:0,mute:[true,true,true,true]}
 p.message({type:'init',cfg,run:true})
 function peak(blocks){
  let high=0
  for(let i=0;i<blocks;i++){
   p.process([],[out])
   for(const channel of out)for(const x of channel)high=Math.max(high,Math.abs(x))
  }
  return high
 }
 assert.equal(peak(512),0)
 for(let ambient=1;ambient<=8;ambient++){
  p.message({type:'set',cfg:{...cfg,ambient}})
  assert(peak(1200)>0,'Silent ambience '+ambient)
  p.message({type:'set',cfg})
  peak(512) // allow the engine fade to finish
  assert.equal(peak(256),0)
 }
 console.log('All eight ambiences fade back to silence')
}
