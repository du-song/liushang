// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// This processor runs at the firmware sample rate, independent of UI time.
const qin=Object.freeze([null,
 Object.freeze([4,3,5,7,4,4,3,5]),
 Object.freeze([3,5,5,7,2,5]),
 Object.freeze([2,3,4,5,6,6,7,7]),
 Object.freeze([1,2,3,7,7,5,4,3]),
 Object.freeze([5,7,2,7,6,5,4,3]),
 Object.freeze([3,5,2,4,1,3]),
 Object.freeze([1,6,3,6,1,3,6,5]),
 Object.freeze([7,1,6,6,1,6]),
 Object.freeze([3,4,5,7,3,6,4,6]),
 Object.freeze([1,2,4,3,2,1,5,4]),
 Object.freeze([3,4,3,2,1,3]),
 Object.freeze([3,4,5,6,5,4,2,3]),
 Object.freeze([3,5,6,7,5,6,4,3]),
 // Original sketches for the river cadence and a low ceremonial call.
 Object.freeze([3,5,6,5,7,6,4,3]),
 Object.freeze([3,1,3,4,6,5,2,3])
])
const openString=Object.freeze([null,36,38,41,43,45,48,50])
// Tension at consecutive phrase boundaries. The dip before the climb
// and the break after the peak are part of the score, even on a seek.
const arcPiece=[.08,.14,.23,.38,.43,.48,.54,.58,.47,.36,.48,.55,.63,.53,.32,.49,.65,.82,.65,.81,.9,1,.95,.7,.43,.38,.31,.23,.15,.07,0]
const arcFlow=[.28,.4,.55,.63,.74,.92,.72,.44,.28]
// MIDI writing ranges for the SiZhu patches, not concert instrument limits.
// Low, high, resting centre. Bass beds have their own fundamentals.
const registersByPatch={
 0:[43,84,62], 4:[43,79,59], 5:[45,81,62], 6:[43,76,57], 10:[45,79,61], 11:[48,82,65],
 1:[50,82,63], 15:[43,79,58], 14:[55,87,68], 17:[59,89,72],
 2:[60,86,71], 18:[52,84,65], 20:[43,67,53], 25:[55,76,64],
 22:[48,76,60], 26:[50,74,60], 12:[43,62,54]
}
class River extends AudioWorkletProcessor {
 // The first voice in each set is plucked. The second can bow or
 // breathe in Cantabile, sustain in Drone, or play offbeats in Pulse.
 static get titleCount(){return qin.length} // includes the free setting at ID 0
 static preset(id,palette,size){
  // Cantabile chairs, size, tempo, texture, density, variation, ornament, space.
  const [silk,parts,bpm,weave,density,variation,ornament,space]=[null,
   [[4,18,2,22],2,66,1,39,34,27,51],
   [[6,2,18,22],2,80,3,48,55,23,37],
   [[0,15,18,22],3,62,3,48,38,25,61],
   [[4,1,18,22],2,68,1,32,28,15,39],
   [[4,15,20,12],2,54,1,32,30,17,68],
   [[5,15,20,22],3,60,1,47,38,36,55],
   [[0,1,2,11],4,80,2,54,52,40,47],
   [[5,2,18,22],2,94,2,52,61,34,32],
   [[4,15,18,22],3,56,1,42,38,21,72],
   [[4,15,18,11],3,76,2,59,57,32,31],
   [[4,18,20,12],3,60,1,36,34,22,67],
   [[4,18,2,22],2,64,3,43,45,26,48],
   [[5,2,18,11],3,102,2,55,57,43,34],
   [[5,18,0,11],4,72,3,45,43,30,54],
   [[4,15,20,12],3,66,1,47,41,18,56]
  ][id]
  palette??=[8,10,13,15].includes(id)?2:[5,9,11].includes(id)?1:0
  const p={palette,size:size??parts,voices:silk,vol:[74,70,62,54],bpm,
   first:id===6?1:0,weave,density,variation,ornament,space}
  if(palette===1){
   const [low,wind,tempo,count]=[null,[35,18,60,3],[33,2,68,3],[20,18,56,3],
    [35,18,58,2],[20,18,54,2],[39,20,56,3],[41,2,70,3],[33,2,76,2],[35,18,56,3],[39,18,60,2],
    [53,18,52,4],[20,18,58,3],[35,2,78,3],[35,18,60,3],[53,20,54,3]][id]
   Object.assign(p,{voices:[silk[0],low,wind,12],vol:[74,61,62,49],bpm:tempo,
    first:0,size:size??count,space:Math.max(space,62),weave:id===2?3:1})
  }else if(palette===2){
   const [offbeat,low,drum,tempo]=[null,[10,35,29,100],[6,41,42,108],[10,20,29,96],
    [6,35,29,92],[10,20,29,88],[52,53,27,112],[52,41,42,116],[52,53,27,108],[10,35,29,94],[33,39,42,92],
    [10,53,29,80],[6,35,29,88],[6,35,29,118],[10,35,29,98],[6,35,27,84]][id]
   Object.assign(p,{voices:[silk[0],offbeat,low,drum],vol:[74,76,59,68],bpm:tempo,
    first:0,size:size??4,weave:id===8?3:2,space:Math.min(space,58)})
  }
  if(id===10&&palette===2)p.vol=[63,78,59,94]
  if(id===8&&palette===2)p.vol=[68,65,56,81]
  if(id===6&&!palette)p.vol=[65,76,71,54]
  if(id===5&&palette===1)p.vol=[64,74,62,49]
  if(id===9&&palette===1)p.vol=[68,60,66,54]
  if(id===11&&palette===1)p.vol=[72,61,61,47]
  if(id===12&&!palette)p.vol=[75,65,56,50]
  if(id===13&&palette===2)p.vol=[73,65,55,63]
  if(id===14&&!palette)p.vol=[74,70,62,53]
  if(id===15&&palette===2)p.vol=[75,60,61,72]
  if(p.size===1){p.voices[0]=p.voices[p.first];p.first=0}
  return p
 }
 static tension(q,i=0){
  const arc=q.story?arcPiece:arcFlow
  const n=(q.serial??0)%(arc.length-1)
  const u=Math.min(1,Math.max(0,i/q.length))
  return arc[n]+(arc[n+1]-arc[n])*u*u*(3-2*u)
 }
 static reading(id){
  // Standard relative tuning. The open-string extract is raised one octave.
  return qin[id].map(string=>openString[id===10&&string===2?1:string]+([1,4,12,13,14].includes(id)?24:12))
 }
 static meter(id){
  return ({4:[2,2,4,2,2,2,2,4],5:[2,4,2,2,2,2,2,4],6:[4,2,2,4,2,4],
   7:[4,2,2,2,2,2,2,4],8:[2,2,4,2,2,4],9:[4,2,2,4,4,2,2,4],10:[2,2,4,2,4,2,4,4],
   11:[6,2,4,2,4,6],12:[2,4,2,4,2,2,1,5],13:[2,1,1,4,2,2,2,6],
   14:[3,1,4,2,2,3,2,5],15:[4,2,3,2,4,2,2,5]})[id]??qin[id].map(()=>id===3?3:2)
 }
 // Interpret the same subject for both transports. Work in five-note
 // scale steps so a change of contour never introduces a chromatic note.
 static model(c,source,cycle=0){
  const id=c.origin,f=c.fidelity??70
  const ref=River.reading(id),time=River.meter(id)
  if(f===100)return ref.map((k,i)=>[k,time[i]])
  const scale=[0,2,5,7,9]
  const step=k=>5*Math.floor(k/12)+scale.indexOf(k%12)
  const pitch=d=>Math.floor(d/5)*12+scale[d%5]
  const shape=ref.map(step),n=shape.length
  const seed=(c.seed+Math.imul(cycle,2654435761))>>>0
  const free=source[(c.offset+cycle)%source.length]
  const direction=i=>Math.sign(shape[i]-shape[i-1])
  // Protect endpoints, then the turn at the largest leap. Vary interior
  // notes in a stable order while the slider moves.
  const inside=shape.map((_,i)=>i).slice(1,-1)
  const importance=i=>Math.abs(shape[i]-shape[i-1])+((seed>>>(3*i))&7)/8
  inside.sort((a,b)=>importance(b)-importance(a))
  const order=[0,n-1,...inside]
  const kept=Math.round(Math.max(0,f-50)*n/50)
  const tune=[shape[0]]
  for(let i=1;i<n;i++){
   const prev=tune[i-1],sign=direction(i)
   const distance=Math.abs(shape[i]-shape[i-1])
   const width=distance>1?Math.ceil(distance/2):1+((seed>>>i)&1)
   const next=prev+sign*width
   const near=shape[i]+(sign||1)*(distance>1?-1:1)
   tune.push(f<=50?next:order.indexOf(i)<kept?shape[i]:near)
  }
  if(f<=50){
   // Move the entire contour into range. Clipping individual notes
   // would flatten the ascending line of Wild Geese.
   const low=Math.min(...tune),high=Math.max(...tune)
   const delta=Math.max(step(43)-low,Math.min(step(81)-high,
    Math.round((Math.min(...shape)+Math.max(...shape)-low-high)/2)))
   for(let j=0;j<n;j++)tune[j]+=delta
  }
  if(f<50){
   // Below half the flute takes over, leaving a short island of the
   // subject in its own rhythm. Fit it to the reference register.
   const count=Math.round(n*(f/50)**1.5),start=(seed>>>8)%(n-count+1)
   for(let i=0;i<n;i++){
    if(i>=start&&i<start+count)continue
    const [a,b,k]=free[i%free.length]
    const d=step(k-19)
    tune[i]=d+5*Math.round((shape[0]-d)/5)
    time[i]=Math.max(1,Math.min(5,b-a))
   }
  }
  // Borrow time between neighbours without moving the final release.
  const pairs=Math.ceil(Math.min(1,(100-f)/75)*Math.floor(n/2))
  for(let j=0;j<pairs;j++){
   const i=2*((j+(seed>>>11))%Math.floor(n/2))
   let swap=(seed>>>i)&1
   if(id>=11&&time[i+swap]===1)swap=1-swap
   if(time[i+swap]>1){time[i+swap]--;time[i+1-swap]++}
  }
  if(id===10&&f>50&&kept>=3&&tune[1]!==tune[0]){
   // Spend one retained note on the unison rather than another leap.
   tune[1]=tune[0]
   const swap=order[kept-1]
   tune[swap]=shape[swap]+(direction(swap)||1)
  }
  return tune.map((d,i)=>[pitch(d),time[i]])
 }
 // Plan a single focal gesture on the existing line. No note edits.
 // Thresholds are Liushang defaults, not historical performance rules.
 static focus(plan,c){
  const amount=c.ornament
  if(!amount||!plan)return null
  const serial=plan.serial??0
  const audible=t=>River.melodic(c,t)&&!c.mute[t]&&c.vol[t]>0&&(!c.free||t!==c.live)
  const t=audible(plan.lead)?plan.lead:plan.events.find(e=>audible(e.t))?.t
  if(t==null)return null
  const z=c.voices[t],line=plan.events.filter(e=>e.t===t)
  if(!line.length||z===12)return null // K2 on bells is the strike point
  const seed=c.seed>>>0
  const returnHome=plan.phase===3
  const id=c.fidelity===0?0:c.origin
  const bright=plan.subject===1||plan.subject===3
  const story=plan.story,title=story?.title
  // Prefer one characteristic attack at a recognisable structural point.
  // Never alter the timing or pitch sequence to force an ornament.
  const bloom=bright&&[0,4].includes(z)&&amount>=18
  const sigh=id===6&&['叹息','催吟','回叹','长吟'].includes(title)
  const torrent=id===7&&z===0&&[17,23].includes(serial)
  const stumble=id===8&&z===5&&[8,21].includes(serial)
  if(story&&id===1&&!bright&&amount<45&&![2,6,8,12,16,19,21,23,26,28].includes(serial))return null
  if(story&&id===5&&title!=='悬月'&&amount<30)return null
  if(story&&id===4&&(serial===29||amount<40&&![1,3,7,10,14,17,19,21,25,27].includes(serial)))return null
  if(story&&id===8&&title==='回稳')return null
  if(story&&id===10&&[0,17,21,29].includes(serial))return null
  // Space out conspicuous gestures even at maximum Ornament. A specific
  // capture can be replayed without any previous phrase or random state.
  const ticket=(seed%100+serial*39)%100
  const strong=(serial+(seed&1))%2===0&&!returnHome
  const feature=bloom||amount>=20&&(
   sigh&&[1,14,15,17].includes(z)&&serial>=14&&serial<=21||
   torrent||stumble||id===9&&z===18&&title==='云起'&&serial%2===0)
  const chance=feature?100:Math.min(75,.85*amount+Math.min(bright?20:15,.65*amount))
  if(serial!==0&&ticket>=chance)return null
  if(!feature&&serial===0&&amount<30&&ticket>=amount*2)return null
  const top=Math.max(...line.map(e=>e.k))
  let best=null
  for(let i=0;i<line.length;i++){
   const e=line[i],prev=line[i-1]
   const ms=(e.b-e.a)*15000/c.bpm
   const rise=prev&&prev.b===e.a?e.k-prev.k:0
   const last=i===line.length-1,crest=e.k===top
   const held=ms>=540&&e.b-e.a>=3
   const long=ms>=920&&e.b-e.a>=4
   const intensity=amount/100
   const offer=(name,knob,limit,priority,shape='swell')=>{
    if(story){
     if(id===1&&name!=='泛音'){if(!last||!held)return;limit*=.66}
     if(id===2){
      if(name==='揉弦'&&title==='渔问')return
      if(name==='轮指'&&plan.events.some(x=>x.t!==t&&x.a<e.b&&x.b>e.a))return
      if(name==='气震音'&&!last)return
      if(name==='揉弦'||name==='气震音')limit*=.58
     }
     if(id===3&&name!=='泛音'){if(!last)return;limit*=.74}
     if(id===4){if(!last||!held)return;limit*=.56;if(name==='揉弦')shape='late'}
     if(id===5){
      if(!last||!long)return
      if(title==='悬月')priority+=5
      limit*=.66
     }
     if(id===6){
      if(sigh&&name==='揉弦'&&held){priority+=11;limit*=.72+.65*River.tension(plan,e.a)}
      if(name==='轮指'&&story.section!==3)return
     }
     if(id===7&&name==='摇指'&&!torrent)return
     if(id===8){
      if(name==='轻弹')priority+=10
      if(name==='轮指'&&(!last||serial===0))return
      if(name==='揉弦')limit*=.6
     }
     if(id===10){
      if(!last||!held)return
      if(name==='吟猱')shape='late'
      limit*=.76
     }
     if(id===9){
      if(!held||!last&&z!==18)return
      limit*=.53
      if(z===18&&name==='气震音')shape='late'
     }
    }
    const rank=priority+Math.min(ms,1600)/200+(last?3:0)+(crest?1:0)
    if(best&&best.rank>=rank)return
    const peak=Math.min(127,Math.round(limit*(.34+.66*intensity)*(returnHome ? .76 : 1)))
    best={a:e.a,b:e.b,t,name,knob,shape,rank,peak}
   }
   if(ms<205)continue
   // Separate a pair of equal plucks by relaxing the second attack.
   // Preserve the note count and duration, even in the faster scene.
   if([0,5,6,10].includes(z)&&prev&&prev.b===e.a&&prev.k===e.k&&
      ms>=270&&ms<540&&(e.b-e.a===prev.b-prev.a||id===8&&title==='错步')&&e.v>=60)
    offer('轻弹',null,22,4,'soft')
   if(z===4||z===0||z===10){
    // One light contact on the harmonics. Keep the others clean.
    if(bright&&crest&&amount>=18&&z!==10){
     offer('泛音',3,z===4?110:87,18,'attack')
     continue
    }
    if(z===4){
     if(held&&!bright&&plan.subject!==2)offer('吟猱',1,38,5)
    }else if(z===0){
     if(long&&(strong||torrent)&&amount>=40&&!plan.subject)offer('摇指',0,94,12,'roll')
     else if(held&&!bright)offer('揉弦',1,36,5)
    }else if((last||crest)&&ms>=390&&bright)offer('泛音',3,74,7,'attack')
   }else if(z===1||z===14||z===15||z===17){
    // The SiZhu scoop approaches from below. A falling interval is
    // deliberately not treated as an upward slide.
    if(strong&&amount>=34&&rise>=2&&rise<=3&&ms>=390&&i>0)
     offer('滑音',3,rise===3?49:33,rise===3?16:9,'attack')
    else if(held||last&&ms>=405)offer('揉弦',1,z===17?36:z===14?42:z===15?60:54,6)
    else if(last&&ms>=300&&plan.subject===2&&plan.turn===1)offer('揉弦',1,27,3)
   }else if(z===5||z===6||z===11){
    if(long&&(strong||stumble)&&amount>=30)
     offer(z===11?'轮音':'轮指',0,z===5?99:z===6?87:80,12,'roll')
    else if(held&&z!==11)offer('揉弦',1,z===6?26:34,5)
   }else if([2,18,20,22,25,26].includes(z)){
    // K1 produces repeated tonguing. Keep the natural attacks and
    // open the breath only after the note has settled.
    const limit={2:48,18:36,20:30,22:18,25:28,26:33}[z]
    if(held||last&&ms>=450)offer('气震音',1,limit,5)
   }
  }
  return best
 }
 endGesture(){
  const g=this.gesture
  if(!g)return
  if(g.knob!==null)this.s.gesture(g.t,g.knob,0)
  this.gesture=null
  this.send({soundingTechnique:false})
 }
 shapeGesture(){
  const g=this.gesture
  if(!g||g.shape==='soft')return
  // Use the fractional beat clock so tempo changes do not retrigger a note.
  const u=Math.min(1,Math.max(0,(this.grid-g.start-this.tick/(this.span||this.unit))/(g.b-g.a)))
  const shape=g.shape
  const level=shape==='attack'?1:shape==='roll'?(u<.12||u>=.89?0:1):
   shape==='late'?Math.max(0,Math.min(1,(u-.5)/.21,(1-u)/.24)):
   Math.min(1,Math.max(0,(u-.21)/.34),Math.max(0,(1-u)/.28))
  const value=Math.round(g.peak*level)
  if(value!==g.value){
   if(Boolean(value)!==Boolean(g.value))this.send({soundingTechnique:value>0})
   this.s.gesture(g.t,g.knob,value)
   g.value=value
  }
 }
 constructor({processorOptions:{module,source}}){
  super()
  this.s=new WebAssembly.Instance(module,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
  this.s._initialize()
  this.fs=this.s.start()
  this.samples=new Int32Array(this.s.memory.buffer,this.s.render(),256)
  this.source=source
  this.port.onmessage=e=>this.message(e.data)
  this.tick=0
  this.time=0
  this.pos=0
  this.seq=0
  this.live=null
  this.held=[]
 }
 send(data){this.port.postMessage(data)}
 clear(){this.endGesture();for(let t=0;t<4;t++)this.s.stop(t);this.held=[];this.live=null}
 off(t){
  if(this.gesture?.t===t)this.endGesture()
  if(this.held[t])this.s.key(t,this.held[t].note,0)
  this.held[t]=null
 }
 cancelReply(){
  if(this.reply){
   this.off(this.reply.track)
   this.reply=null
   this.send({answer:null})
  }
 }
 stopListening(){
  this.pending=false;this.recorded=[]
  this.cancelReply()
  this.send({input:''})
 }
 memorySpan(){
  const m=this.cfg.memory
  return this.fs*(m<=50?45+.9*m:90+1.2*(m-50))
 }
 reportTheme(){
  this.send({theme:this.theme})
 }
 message(m){
  if(m.type==='init'){
   const saved=m.keep&&this.theme
   this.clear()
   this.cfg=m.cfg
   this.time=this.tick=this.pos=this.seq=this.grid=this.flowStep=0
   this.accented=false;this.quoted=0;this.previous=null;this.seam=null;this.recent=[];this.landing=60;this.lastKey=0
   this.stopListening()
   this.theme=saved||null
   this.age=0;this.passes=0;this.again=0
   this.reportTheme()
   this.fixed=m.plan||null
   this.score=m.cfg.song?(m.score??River.score(this.cfg,this.source)):null
   if(this.score)this.seq=m.at??m.plan?.serial??0
   m.cfg.voices.forEach((v,t)=>this.s.patch(t,v,[-21,16,6,-9][t]))
   this.running=m.run;this.next();if(m.pin)this.fixed=this.current;this.mix()
  }else if(m.type==='set'){
   const old=this.cfg
   this.cfg=m.cfg
   if(this.score&&(old.fidelity!==m.cfg.fidelity||old.variation!==m.cfg.variation))
    this.score=River.score(this.cfg,this.source)
   if(!m.cfg.ornament||this.gesture&&old.voices[this.gesture.t]!==m.cfg.voices[this.gesture.t])this.endGesture()
   this.cfg.voices.forEach((v,t)=>{
    if(v!==old.voices[t]){this.s.stop(t);this.held[t]=null;this.s.patch(t,v,[-21,16,6,-9][t]);if(this.live?.t===t)this.live=null}
   })
   if(old.free!==this.cfg.free||old.live!==this.cfg.live)this.stopListening()
   if(this.reply&&!River.melodic(this.cfg,this.reply.track))this.cancelReply()
   if(this.cfg.free)this.off(this.cfg.live)
   for(let t=0;t<4;t++)if(!this.audible(t))this.off(t)
   if(this.reply&&!this.audible(this.reply.track))this.cancelReply()
   this.mix()
   if(this.score&&!this.fixed&&!this.running&&!this.time){
    this.current=this.compose(this.seq-1)
    this.present()
   }else if(m.cfg.voices.some((z,t)=>old.voices[t]!==z)||old.weave!==this.cfg.weave){
    // Changing patch in a loop keeps the phrase clock and pitch classes.
    const t=this.current.lead,z=m.cfg.voices[t]
    if(old.voices[t]!==z){
     const melody=this.current.events.filter(e=>!e.role)
     const shift=River.quoteShift(melody.map(e=>e.k),z)
     this.current={...this.current,events:melody.map(e=>({...e,k:River.fit(e.k+shift,z)}))}
    }
    this.current=this.arrange(this.current)
    if(this.fixed)this.fixed=this.current
    this.present()
   }else if(!this.running&&!this.fixed&&!this.time){this.seq=0;this.quoted=0;this.recent=[];this.next()}
   else this.focus=River.focus(this.current,this.cfg)
  }else if(m.type==='run'){
   if(m.on&&!this.time&&this.current.subject&&!this.quoted)this.quoted=1
   this.running=m.on;this.mix()
   if(!m.on){this.clear();this.stopListening()}
  }else if(m.type==='pin'){
   this.fixed=m.on?this.current:null
  }else if(m.type==='forget'){
   this.stopListening()
   this.theme=null;this.reportTheme()
  }else if(m.type==='press'){
   this.release()
   this.cancelReply()
   const t=m.track
   if(!this.audible(t))return
   this.off(t)
   if(this.cfg.voices[t]===20&&River.bed(this.cfg,t)==='drone')this.s.xun_breath(t,-1)
   const normal={33:93,39:69,41:30}[this.cfg.voices[t]]
   if(normal!=null){
    this.s.gesture(t,1,0);this.s.gesture(t,2,normal);this.s.gesture(t,3,0)
   }
   this.live={t,n:m.k,start:this.time}
   this.s.key(t,m.k,102)
   if(this.running&&!this.cfg.free){
    this.pending=true;this.replyTo=t;this.lastKey=this.time
    this.send({input:'Listening to the keys…'})
   }
  }else if(m.type==='lift' && this.live?.n===m.k)this.release()
 }
 release(){
  if(!this.live)return
  const {t,n,start}=this.live
  this.s.key(t,n,0)
  if(this.pending&&this.running&&!this.cfg.free){
   this.recorded.push({start,n,end:this.time})
   this.recorded=this.recorded.slice(-16)
   this.send({input:this.recorded.length<2?'Play one more note for a reply.':this.recorded.length+' notes · pause for a reply.'})
   this.lastKey=this.time
   this.replyTo=t
  }
  this.live=null
 }
 mix(){
  const c=this.cfg
  this.s.space(c.space,this.running?c.ambient:0,0)
  c.vol.forEach((v,t)=>{
   // A sparse low pluck decays alone. Repeated strokes build up in Pulse.
   const trim=c.voices[t]===33?(c.palette===2?-7:4):c.voices[t]===41?-3:0
   this.s.volume(t,this.audible(t)?Math.max(1,Math.round(v*1.22)+trim):0)
  })
 }
 // Each entry in the score is independently addressable. Work in scale degrees
 // until orchestration so changes of instrument do not change the composition.
 static get chapters(){return [0,3,9,18,24,30]}
 static score(c,source){
  const f=c.fidelity??70,id=f&&c.origin||0
  const root=c.origin?53:48,scale=[0,2,4,7,9]
  const pitch=d=>root+12*Math.floor(d/5)+scale[(d%5+5)%5]
  const degree=k=>5*Math.floor((k-root)/12)+scale.indexOf(((k-root)%12+12)%12)
  const cell=i=>source[i].map(([a,b,k],j,line)=>[degree(k-24+(c.origin?5:0)),(line[j+1]?.[0]??b)-a])
  const A=id?River.model(c,source).map(([k,t])=>[degree(k),t]):cell(c.offset)
  const head=A.slice(0,3),tail=A.slice(-3)
  const shift=(line,n)=>line.map(([d,t])=>[d+n,t])
  const mirror=line=>line.map(([d,t])=>[line[0][0]*2-d,t])
  const join=(line,last,step=0)=>shift(line,last.at(-1)[0]+step-line[0][0])
  const rhythm=(line,times)=>line.map(([d],i)=>[d,times[i%times.length]])
  const hold=(d,t)=>[[d,t]]
  const turn=(d,n)=>[[d,2],[d+n,1],[d,1],[d-n,4]]
  let seed=c.seed>>>0
  const rand=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
  const variety=c.variation/100,side=rand()<.5?1:-1
  const contrast=cell((c.offset+1+Math.floor(rand()*(source.length-1)))%source.length)
  const answer=join(mirror(head),head,side)
  const B=join(id&&rand()<f/100?mirror(A):contrast,tail,-1)
  const centre=Math.round(A.reduce((sum,e)=>sum+e[0],0)/A.length)
  const home=5*Math.round(centre/5),hinge=home+(centre<home?-2:3)
  const pivot=tail[2][0],opening=id?c.first??0:c.lead
  const reply=opening===1?0:1,wind=2
  const cuts=River.chapters,score=[]
  let start=0
  // Develop each reading in its own way inside the shared five chapters.
  // Leave the two subject statements and the long-range call intact.
  let question
  function write(title,voice,power,notes,air=1,exact=false){
   const serial=score.length,section=cuts.findLastIndex(i=>i<=serial)
   let lift=0
   if(id===1){
    // Three statements, with the middle one up an octave.
    if(serial===3)title='一弄'
    if(serial===13){title='二弄';voice=reply;notes=shift(A,5);exact=true;air=2}
    if(serial===24){title='三弄';power*=.89;air+=2}
    if([6,16,22].includes(serial)){
     title='折枝'
     notes=[...rhythm(head,serial===6?foot:quick),...notes.slice(3)]
    }
   }else if(id===2){
    // An answer starts on the unresolved note of its own question.
    if([5,11,15,18,20].includes(serial)){
     title='渔问';voice=opening;air=1
     notes=[...notes.slice(0,-1),[lastDegree(notes)+1,section===3?2:4]]
     question=notes.slice(-3)
    }else if([6,12,16,19,21].includes(serial)){
     title='樵答';voice=reply
     const retort=question.slice().reverse().map(([d],i)=>[d,(section===3?quick:foot)[i]])
     notes=[...retort,...join(notes.slice(3),retort,-1)]
     if(serial===21)notes=[...retort,...peak,[summit-1,2],[summit,8]]
    }
   }else if(id===3&&[4,6,7,10,12,15,16,19,22,25].includes(serial)){
    title='雁阵'
    const flight=section===3||serial===16?[1,1,2]:[2,2,4]
    const flock=(h,i)=>[[h,flight[0]],[h-(i%2),flight[1]],[h-2,flight[2]]]
    notes=Array.from({length:serial===22?4:serial===15||serial===19?3:2},
     (_,i)=>flock(centre+3+section%2-i*2+(serial%3),i+serial)).flat()
    air=section===3?0:2
   }else if(id===4&&!exact&&serial<29){
    power*=.91
    if([4,5,6,7,10,12,13,14,16,18,19,22,25,27].includes(serial)){
     title=section===3?'轻拨':'低语'
     let key=centre
     notes=notes.map(([d,t],i)=>{
      key+=Math.sign(d-key)
      return [key,i===notes.length-1?t+2:t]
     })
     lift=-3
    }
   }else if(id===5&&[2,4,6,8,10,13,14,17,19,22,25,27].includes(serial)){
    title='悬月'
    // Keep an upper common tone across shifts of the lower line.
    const moon=centre+3
    notes=[[moon,section===3?3:6],...notes.slice(1,section===3?7:4),[moon,section===3?4:8]]
    power*=.9;air=1
   }else if(id===6&&[2,5,7,8,10,12,14,15,16,18,19,20,22,25,28].includes(serial)){
    title=serial<14?'叹息':serial<=20?'催吟':'回叹'
    const rise=serial<14?0:serial<=20?Math.floor((serial-12)/2):1
    const sigh=key=>[[key+1,1],[key,Math.max(2,6-rise)]]
    const base=centre+rise+(serial%2)
    notes=[...sigh(base),...notes.slice(1,section===3?6:4),...sigh(base-1)]
    power*=.84+.05*rise
   }else if(id===7&&[2,4,6,7,10,11,12,14,15,16,18,19,20,22,25,27].includes(serial)){
    // A trickle of two attacks grows into overlapping crests, then
    // releases backwards. The next wave starts where the last fell.
    const level=serial===22?5:section===3?4:serial>=25?1:serial>=14?3:serial>=10?2:1
    title=serial===22?'飞瀑':level>=3?'奔流':level===2?'汇流':'涟漪'
    const wave=level===1?[3,2,3]:level===2?[2,1,3]:level===3?[1,1,2]:[1,1,1]
    const direction=serial===22?-1:1
    // Take the previous landing or its neighbour, placed near the
    // starting bank. The octave planner resolves the actual handoff.
    const bank=centre+(direction<0?5:-(level>>1))+serial%2
    const bankEnd=degree(score.at(-1).line.at(-1).k)
    const pickup=bankEnd+5*Math.round((bank-bankEnd)/5)
    notes=[]
    for(let i=0;i<level+1;i++){
     const d=pickup+i*direction
     const splash=(i+serial+(rand()<variety?1:0))%2?2:3
     notes.push([d,wave[0]],[d+splash*direction,wave[1]],[d+direction,wave[2]])
    }
    notes.at(-1)[1]+=level<=2?1:serial===22?4:0
    air=level>=3?0:1
   }else if(id===8&&[2,4,5,6,7,10,11,12,14,15,16,18,19,20,22,25,27].includes(serial)){
    // Rotate 3+3+2 over the common pulse. Subdivide only as it crests.
    const lilt=[[3,3,2],[2,3,3],[3,2,3]][(serial+(c.seed>>>6))%3]
    title=serial===22?'回稳':'错步'
    const steps=section===3||serial===16?3:2
    const original=notes
    notes=[]
    for(let i=0;i<steps*3;i++){
     const d=original[i%original.length][0]
     const t=(serial===22?[2,2,4]:lilt)[i%3]
     if(steps===3&&t===3)notes.push([d,2],[d+side,1])
     else notes.push([d,t])
    }
    air=0
   }else if(id===9&&[2,4,5,6,8,10,11,12,13,14,15,16,17,18,19,20,22,23,25,27,28].includes(serial)){
    // The top voice hovers above a moving horizon, only resolving
    // the suspended seconds on the descent after the crest.
    const horizon=Math.round(2.5*Math.sin((serial-8)*.36))
    const d=centre+horizon
    title=serial<13?'水影':serial<=20?'云起':'云散'
    const cloud=section===3?[2,1,3]:[5,3,6]
    const drift=figure(d,cloud,serial%3===0)
    notes=[[d-2,section===3?2:4],...drift]
    if(section===3)notes.push(...figure(d+2,quick,true))
    notes.push([d+(serial>20?0:1),section===3?4:6])
    lift=horizon*2;air=1
   }
   if(id===10&&!exact){
    // In the slow-shang tuning strings I and II sound in unison.
    // Keep that pair as a bass challenge. Answer it with increasingly
    // short fragments of the tail, then pull the line down in octaves.
    const low=A[0][0],strike=A[2][0]
    const pair=[[low,2],[low,2]],blade=tail.map(([d])=>d)
    if(serial===0){title='慢商';notes=[...pair,[strike,8]];air=2;lift=-7}
    if([2,4,5,6,7,10,11,12,14,15,16,18,19,20,22,25,27,28].includes(serial)){
     const attack=section===3||serial===16
     const rise=section===4?0:section===1?serial%2:Math.min(4,Math.floor((serial-8)/3))
     const offset=rand()<variety?side:0
     const [a,b,d]=blade.map(k=>k+rise)
     title=section===4?'余响':attack?'奋击':serial<9?'应弦':'蓄锋'
     const call=serial%2?[[strike+rise,3],[strike+rise-1,1]]:pair
     notes=[...call,[a,2],[b+offset,2],[d,5]]
     if(section===2||serial===7)notes.push([d-1,1],...figure(a+side,foot,serial%2),[low,4])
     if(attack){
      const cut=(key,sign)=>[[key,1],[key+sign,1],[key+2*sign,2]]
      notes=[...call,...cut(a,1),...cut(b,-1),[d,2]]
      if(serial===19)notes=[...cut(d,side),[strike,4],[strike+1,2],...cut(a,-side)]
      if(serial!==22)notes.push(...cut(d+offset,side),...cut(b+1,-1),[a,2],[strike,4])
      else notes.push([strike,2],[low,2],[low,7])
     }
     if(section===4)notes=serial===25?[...pair,[strike,4],[a,4],[d,8]]:
      serial===27?[[strike,5],[b,3],[d,5]]:[[low,4],[d,8],[low,10]]
     air=1;lift=rise-4
    }
    if(serial===17){title='屏息';notes=[[low,3],[low,1],[strike,6]];air=4}
    if(serial===21){
     title='裂帛';voice=opening
     notes=[[low,2],[low,2],...figure(strike+2,[1,1,2]),...figure(strike+4,[1,1,2],true),
      [strike+5,2],[strike+4,2],[strike+3,2],[strike+2,2],[strike,2],[low,4]]
     air=2
    }
    if(serial===23){title='顿止';notes=[[low,2],[low,2],[strike,6]];air=4}
    if(serial===29){title='归弦';notes=[[strike,4],[low,4],[low,14]];air=6;lift=-12}
   }
   // Give each crest a different trajectory. Preserve both subject
   // statements and the slower three-note recall at the end.
   if(id===1&&section===3){
    power*=.86
    if(serial===21){title='疏影';voice=reply;notes=[...figure(centre+2,foot,true),[pivot,7]]}
   }
   if(id===2&&title==='樵答')air=section===3?1:2
   if(id===3&&serial===21){
    title='合阵';notes=[...figure(centre+3,foot,true),[centre+1,6],[centre,5]]
    power*=.91
   }
   if(id===4&&section===3){
    power*=.88
    if([19,20,21].includes(serial)){
     voice=serial===20?opening:reply;title='慢弓'
     notes=[...figure(centre+serial-20,slow,serial===20),[centre,serial===21?9:5]]
     lift=-4
    }
   }
   if(id===5&&section===3){
    power*=.86
    if(serial===21){title='悬月';notes=[[centre+3,7],[centre+1,4],[centre+3,10]]}
   }
   if(id===6&&serial===21){
    title='长吟';voice=opening
    notes=[...figure(centre+1,foot),[summit-2,2],[summit-1,3],[summit,9]]
   }
   if(id===8&&[6,21].includes(serial))lift=-8
   if(id===8&&serial===25){
    // The returning dancer misses a step, then settles on the long beat.
    const [first,second]=notes
    first[1]++;second[1]--
   }
   if(id===9){
    if(serial===21){
     voice=opening;title='云起';power*=.90
     notes=[...figure(centre+2,foot),[centre+4,5],[centre+2,8]]
    }
    if([5,11,14,20,23,27,28].includes(serial)){
     const response=serial===11||serial===23
     if(response)voice=wind
     const sparse=[]
     for(const [j,note] of notes.entries()){
      if(j%2&&j<notes.length-1&&(j<5||response||serial>24))sparse.at(-1)[1]+=note[1]
      else sparse.push([...note])
     }
     notes=sparse;power*=response?.85:.91
     if(serial===23)air+=2
    }
   }else if(id===11){
    // Three circuits of three turns. Let the breath grow into the high
    // register and contract again, always landing on the same low note.
    const turns=[4,6,8,10,12,14,18,20,22].indexOf(serial)
    const temple=A[0][0]
    if(serial===3||serial===24){title='入定';air=2}
    else if(turns>=0){
     const cycle=Math.floor(turns/3),step=turns%3
     const height=[1,2,3,2,4,3,4,5,2][turns]
     const crest=temple+height
     voice=step===1?wind:opening;title='回转'
     const path=cycle===0?[[crest,5]]:cycle===1?[[crest-1,2],[crest,5]]:
      [[crest-2,2],[crest,3],[crest-side,2],[crest,3]]
     notes=[[temple,4],...path,[temple+1,2],[temple,6+step]]
     air=1;power*=.9
    }else if(serial>2){
     title='梵响';voice=serial===21||serial===15?wind:opening
     const d=serial>=24?temple:centre+(section===3?3:side)
     notes=serial===29?[[temple-2,5],[temple,13]]:
      [...figure(d,serial===21?foot:slow,serial%4===1),[serial%4===1?temple-2:temple,serial>23?9:6]]
     power*=.87
    }
   }else if(id===12){
    // Seven syllables in 2 + 2 + 3, the last one sung over two pitches.
    // Repeat the words in another voice, varying the farewell after them.
    if([3,13,24].includes(serial)){
     title=serial===3?'一叠':serial===13?'二叠':'三叠'
     voice=serial===13?reply:opening;notes=A;exact=true
     power*=serial===24?.85:1;air=serial===24?4:2
    }else if([4,14,25,5,15,26].includes(serial)){
     const verse=serial<9?0:serial<18?1:2
     const end=[5,15,26].includes(serial)
     voice=end?opening:reply;title=end?'送别':'劝酒'
     if(end){
      notes=join(rhythm(mirror(A),[3,3,2,4,2,2,2,6+verse*2]),tail,side)
      if(verse===2)notes=notes.slice(4)
     }else{
      // Take the final syllable as the first breath of the flute answer.
      const arc=[2,3,1][verse]
      notes=[[pivot,4],[pivot+1,2],[pivot+arc,5],[pivot+arc-1,3],
       ...rhythm(tail,[2,1,verse===1?7:5])]
      if(verse===2)notes=[notes[0],...notes.slice(-3)]
     }
     if(verse===2)power*=.81
    }else if(serial===17||serial===23||serial===28){
     title='西出';voice=reply;notes=[...rhythm(tail,[3,2,5]),[pivot-1,serial===28?10:6]];air=3
    }
   }else if(id===13){
    // One plucked ending binds three increasingly busy variations.
    if([8,17,23,27].includes(serial)){
     title='合尾'
     const rise=serial===8?0:serial===17?2:serial===23?4:-1
     notes=[...figure(centre+rise,foot,reflect),...rhythm(tail,[2,2,4])]
     air=0
    }else if([5,10,12,15,18,20,22,25].includes(serial)){
     title='翻花'
     const at=centre+(section===3?3:serial%3-1)
     const cells=section===3?3:serial===25?1:2
     notes=Array.from({length:cells},(_,j)=>figure(at+j*side,quick,!!(j%2))).flat()
     notes.push([at+1,2],[at,2]);air=0
    }
   }else if(id===14){
    // Change the head, preserve just the three landing tones. The players
    // pass the line over the water in long breaths, not at every bar.
    const b=serial
    voice=[0,1,0,0,0,1,1,2,0,1,1,0,2,2,1,0,0,1,2,2,0,1,0,1,0,1,1,2,0,0][b]
    if([8,17,23,28].includes(b)){
     const n=[8,17,23,28].indexOf(b)
     const entry=[...figure([6,8,10,5][n],[[3,2,3],[5,2,2],[2,1,2],[4,3,4]][n],n===1||n===3)]
     if(n===1)entry.push([7,2],[9,3])
     if(n===2)entry.push([11,1],[10,2],[9,2])
     if(entry.at(-1)[0]===8)entry.at(-1)[0]=7
     notes=entry.concat([8,6,5].map((k,j)=>[k,[[3,2,5],[2,3,6],[2,2,4],[4,3,8]][n][j]]))
     title='归舟';air=n===3?2:1
    }else if([1,5,9,11,14,16,19,21,22,25,27].includes(b)){
     const high=b>=18&&b<=22
     const at=({1:4,5:6,9:5,11:7,14:6,16:8,19:9,21:10,22:8,25:6,27:4})[b]
     const shift=b>=9&&b<=16?((c.seed>>>(b-8))&1?1:-1):0
     const a=figure(at+shift,high?[2,1,2]:[4,2,3],b%3===1)
     const reach=b===21?12:at+(b%2?2:-1)
     notes=[...a,[reach,high?3:4],...figure(reach-1,high?[1,2,3]:[2,2,5],b%2===0)]
     if(high)notes.push([at-2,2],[at-1,3])
     title=high?'急桨':'远浦';air=1
    }
    if(b===29){notes=[[6,4],[3,5],[5,12]];air=3}
   }else if(id===15){
    // Uneven spans between open strings give the drum a moving address.
    // The return widens through the last five lines instead of looping.
    const b=serial
    voice=b===6||b===12||b===21||b===26?1:0
    if(!exact){
     const at=[-2,0,1,0,0,1,3,2,0,-1,1,0,2,3,1,2,3,0,2,3,4,5,3,1,0,2,0,-1,0,-2][b]
     const group=[0,1,2,1,3,2,0,3,1,2,0,1,3,0,2,1,3,0,1,3,0,2,3,1,0,2,1,3,2,0][b]
     // A different chain of accents for the development, replayable
     // from the score seed even when the player starts in the middle.
     const phase=b>=9&&b<=16?(c.seed>>>(3*(b-9)))&3:0
     const beat=[[4,3,2],[3,2,4],[5,2,3],[2,4,2]][(group+phase)%4]
     const up=b>=18&&b<23,late=b>24
     const stride=up?[[2,1,2],[1,2,3],[3,1,2],[2,2,1]][group]:beat
     // Stretch the string call into a rising answer, then fold it
     // back on itself. Only the ritual entrances repeat the original bow.
     const contour=b<4||b===17||b===24||b===28?[0,-2,0]:
      up?[[0,1,3],[0,2,1],[0,-1,1],[0,1,2]][group]:
      late?[0,2,1]:[[0,-1,1],[0,1,2],[0,-2,-1],[0,2,0]][(group+phase)%4]
     notes=contour.map((x,j)=>[at+x,stride[j]])
     if(b===0||b===17||b===23||b===28){
      notes.push([b===17?3:at+1,b===0?4:6],[b===23?-2:0,6]);air=2
     }else if(b===29){notes=[[-2,5],[0,14]];air=4}
     else{
      const summit=at+([1,3,2,4][group])
      notes.push(...figure(summit,up?[2,1,2]:late?[4,3,4]:[3,2,3],!!(b%2)))
      if(up)notes.push([at+1,1],[at+3,2],[at+2,1])
      notes.push([b===21?5:late?0:at+(b%2?1:-1),up?4:5])
      air=late?2:1
     }
     title=up?'合舞':late?'息鼓':'叩弦'
    }
    lift=-4
   }
   // Lead the holds on either side of the cascade with the plucked seat.
   if(id===7&&(serial===17||serial===23))voice=opening
   // With increasing Variation, subdivide one sustained interval on
   // the way to its destination. Never move a phrase boundary or a quote.
   if(!exact&&id!==8&&id!==15&&!(id===7&&['涟漪','汇流','奔流','飞瀑'].includes(title))&&serial>=4&&serial<=20&&serial!==17&&
      ((c.seed>>>4)+serial*37)%100<variety*100){
    const j=notes.findIndex(([d,t],i)=>t>=3&&Math.abs(notes[i+1]?.[0]-d)>=2)
    if(j>=0){
     const [d,t]=notes[j]
     const passing=d+Math.sign(notes[j+1][0]-d)
     notes=[...notes.slice(0,j),[d,t-1],[passing,1],...notes.slice(j+1)]
    }
   }
   let length=0
   const line=[]
   for(const [i,[d,t]] of notes.entries()){
    const a=length
    length+=t
    let k=pitch(d)
    const prev=line.at(-1),next=notes[i+1]?.[0]
    if(!exact&&prev){
     // Soften an exposed leap when the open-string reduction is spun
     // out into rapid passagework. Keep the two statements literal.
     while(Math.abs(prev.k-k)>14)k+=12*Math.sign(prev.k-k)
     // Smooth the seams of spliced fragments. Hold through an extra
     // repetition, or turn through a neighbour before a repeated pitch.
     if(Math.abs(prev.k-k)>=12&&t>=4)k+=12*Math.sign(prev.k-k)
     if(prev.k===k&&line.at(-2)?.k===k){prev.b=length;continue}
     if(prev.k===k&&next===d)k=pitch(d+(section===3?-1:side))
    }
    line.push({a,b:length,k})
   }
   // An inverted answer can cross several octaves. Fold only the
   // overhanging notes, keeping every pitch class and the entry pitch.
   if(!exact&&Math.max(...line.map(e=>e.k))-Math.min(...line.map(e=>e.k))>26){
    for(const e of line){
     while(e.k>line[0].k+12)e.k-=12
     while(e.k<line[0].k-12)e.k+=12
    }
   }
   // If two developments converge, absorb one interior attack into
   // the previous tone. Keep the next downbeat and cadence intact.
   const before=score.at(-1)?.line
   if(id&&id!==7&&!exact&&line.length>=4&&before?.length===line.length&&
      line.every((e,i)=>e.a===before[i].a&&e.b===before[i].b&&(e.k-before[i].k)%12===0)){
    line[1].b=line[2].b;line.splice(2,1)
   }
   length+=air
   // Keep the 2 + 2 + 3 pulse even over an odd-length transformation.
   // Extend the sounding tail rather than inserting long silences.
   if(id===10&&!exact){
    const excess=length%14
    if(excess&&excess<=air+1&&line.at(-1).b-line.at(-1).a>1){
     length-=excess
     line.at(-1).b=Math.min(length,line.at(-1).b)
    }
    const extra=(14-length%14)%14
    line.at(-1).b+=extra;length+=extra
   }
   if(id===13){
    // End on a two-beat boundary so the last answer resolves into the next.
    const extra=(8-length%8)%8
    if(!exact)line.at(-1).b+=extra
    length+=extra
   }
   score.push({title,section,voice,power,line,start,length,exact,lift})
   start+=length
  }
  // Keep one three-note idea over the whole form. Choose a moving part
  // of A, then carry its accent and interval order through different tempi.
  const cutsOfA=A.slice(2).map((_,i)=>A.slice(i,i+3))
  const moving=cutsOfA.filter(([x,y,z])=>x[0]!==y[0]&&y[0]!==z[0])
  const pick=list=>list[Math.floor(rand()*list.length)]
  const fragment=pick(moving.length?moving:cutsOfA)
  const foot=pick([[3,1,4],[2,3,3],[2,2,4],[4,1,3],[3,2,3]])
  const slow=[foot[0]+1,foot[1]+1,foot[2]+3]
  const quick=foot[0]>=3?[2,1,1]:foot[1]>=3?[1,2,1]:[1,1,2]
  // Move by scale steps. Fold exceptional octave jumps in the extracted
  // material before using it as a tight imitative figure.
  function figure(at,times=foot,invert=false){
   let d=at
   return fragment.map(([key],i)=>{
    if(i){
     const n=key-fragment[i-1][0]
     d+=(invert?-1:1)*Math.max(-3,Math.min(3,n))
    }
    return [d,times[i]]
   })
  }
  const lastDegree=notes=>notes.at(-1)[0]
  const reflect=rand()<variety
  const incline=pick([[0,1,2],[0,-1,1],[0,2,1]])
  const call=figure(centre,foot),echo=figure(lastDegree(call)+side,foot,reflect)
  const openingFoot=rand()<.5?slow:[slow[1],slow[0],slow[2]]
  write('初引',opening,.68,rhythm(head,openingFoot))
  write('遥应',reply,.71,[...call,...hold(hinge,5)])
  write('引入',opening,.79,[...rhythm(head,foot),...join(rhythm(tail,[2,2,5]),head,-1)],2)
  const quote=(title,power)=>write(title,opening,power,A,id===3?8:id?4:2,true)
  quote('呈示',.94)
  write('接尾',reply,.88,[...rhythm(tail,[3,1,4]),...figure(pivot+side)])
  write('换尾',opening,.93,[...A.slice(0,-2),...figure(A.at(-3)[0]+side,foot,reflect)])
  write('对句',wind,.91,rhythm(B,[3,1,2,2,4]))
  write('合流',reply,.95,[...head,...join(rhythm(B.slice(-4),[2,1,2,4]),head,1)])
  write('半收',opening,.81,[...rhythm(tail,[3,2,3]),...hold(hinge,7)],2)
  // Carry the end of each answer into the next question.
  write('移位',reply,.88,[...call,...echo])
  const shadow=figure(lastDegree(echo)-side,foot,true)
  write('倒影',wind,.91,[...shadow,...join(rhythm(tail,[3,2,5]),shadow,1)])
  const broken=incline.flatMap((n,i)=>figure(centre+n,[[3,2,1],[2,2,1],[2,1,1]][i],i===1&&reflect).slice(0,2))
  write('拆句',opening,.94,[...broken,[lastDegree(broken)+side,3]],0)
  const trade=figure(lastDegree(broken),[2,1,3])
  write('接龙',reply,.96,[...trade,...figure(lastDegree(trade)+side,quick,true),...rhythm(tail,[1,1,3])])
  write('回望',opening,.79,rhythm(B.slice().reverse(),[4,2,3,3,4]),2)
  const rise=figure(centre-1,foot)
  write('渐起',reply,.89,[...rise,...turn(lastDegree(rise),side)])
  const climb=rand()<variety?[0,2,1]:[0,1,2]
  const accelerating=climb.flatMap((n,i)=>figure(centre-1+n,[foot,[2,1,3],quick][i]))
  write('催拍',opening,.97,accelerating,0)
  write('追逐',wind,1,[...figure(centre+1,quick),...figure(centre+2,quick,reflect),...turn(centre+3,1)],0)
  write('蓄势',reply,.95,[...rhythm(shift(tail,1),[2,2,2]),...hold(centre+2,7)],2)
  // Let the theme break through the short imitations at the crest.
  const fast=durations=>rhythm(A,durations).concat(figure(pivot+2,[1,2,3]))
  write('紧奏',opening,1.04,fast([2,1,1,2]),0)
  write('高答',wind,1.07,shift(fast([1,1,2,2]),1),0)
  const stretto=[0,1,2,3].flatMap((n,i)=>figure(centre+n,i%2?[1,2,1]:[2,1,1],i%2&&reflect).slice(0,2))
  write('叠进',reply,1.09,stretto,0)
  const summit=Math.max(...A.map(e=>e[0]),centre+2)+4
  const peak=figure(summit-3,quick,fragment[2][0]<fragment[0][0])
  write('极顶',wind,1.18,[...figure(centre+1,quick),...peak,[summit-1,2],[summit,8]])
  write('倾泻',opening,1.08,[...figure(centre+3,quick,true),...figure(centre+1,quick),...rhythm(tail,[1,1,2]),[pivot,4]])
  write('收束',reply,.88,[...rhythm(answer,[2,2,4]),[hinge,7]],3)
  quote('再现',.91)
  write('余韵',reply,.83,[...rhythm(tail,[3,2,5]),...figure(pivot+side)])
  write('归途',wind,.79,[...figure(centre,slow),[home+2,4]])
  write('渐缓',reply,.74,[...rhythm(head,openingFoot),[hinge,5]])
  write('回声',opening,.69,[...rhythm(tail,[4,3,5]),[home+1,6]])
  write('归音',opening,.63,[[hinge,4],[home+1,5],[home,12]],4)
  return score
 }
 static range(z){return registersByPatch[z]??[43,84,61]}
 static fit(k,z){
  const [lo,hi]=River.range(z)
  while(k<lo)k+=12
  while(k>hi)k-=12
  return k
 }
 static quoteShift(keys,z){
  const [lo,hi]=River.range(z)
  const min=Math.min(...keys),max=Math.max(...keys)
  // Prefer the written octave. For an over-wide line minimise overhang.
  let best=Infinity,shift=0
  for(const n of [0,12,-12,24,-24,36,-36]){
   const cost=Math.max(0,lo-min-n)**2+Math.max(0,max+n-hi)**2
   if(cost<best){best=cost;shift=n}
  }
  return shift
 }
 // Find an octave path over the whole score. The two complete statements
 // stay fixed. Minimise wide seams without flattening each line's contour.
 registers(melodic){
  const c=this.cfg,id=c.fidelity===0?0:c.origin
  const key=melodic.join(',')+'|'+c.voices.join(',')
  if(this.route?.score===this.score&&this.route.key===key)return this.route.path
  const choose=v=>melodic.includes(v)?v:melodic[0]??0
  let row=[{cost:0}]
  const path=[]
  for(const [i,s] of this.score.entries()){
   const prev=this.score[i-1]
   let t=choose(s.voice)
   if(s.title==='樵答'&&melodic.length>1){
    const asker=choose(prev.voice)
    if(t===asker)t=melodic.find(n=>n!==asker)
   }else if(i&&!s.exact&&melodic.length===2&&!melodic.includes(s.voice)&&!melodic.includes(2))
    t=melodic.find(n=>n!==choose(prev.voice))
   const z=c.voices[t],[,hi,centre]=River.range(z)
   const ks=s.line.map(e=>e.k)
   const rise=([0,5,8,6,3,3,9,10,7,5,6,3,6,9,5,4][id]||9)*arcPiece[i]
   const target=centre+rise+s.lift
   const options=[]
   // Keep literal statements stable on seek and regeneration. Prefer
   // intact contours, penalising folds against difficult handoffs.
   const shifts=s.exact?[River.quoteShift(ks,z)]:[-48,-36,-24,-12,0,12,24,36,48]
   for(const shift of shifts){
    const keys=ks.map(k=>River.fit(k+shift,z))
    const folds=keys.filter((k,j)=>k!==ks[j]+shift).length
    const low=Math.min(...keys),high=Math.max(...keys)
    const brokenCall=[1,9,26].includes(i)&&keys.slice(0,3).some((k,j)=>k!==ks[j]+shift)
    let cost=(brokenCall?10000:0)+folds*(id===2?65:250)+.45*((high+low)*.5-target)**2
    if(i===21&&[2,6,7].includes(id))cost+=1.2*(hi-high)**2
    if(id===10&&[0,17,21,23,29].includes(i))cost+=3*(48-low)**2
    if(id===8&&i===21)cost+=.9*(72-high)**2
    if(id===5&&high>71)cost+=(high-71)**2
    let best
    for(const from of row){
     const gap=i?Math.abs(from.end-keys[0]):0
     const seam=id===7?4:id===5?2.3:1.6
     const value=cost+from.cost+.18*gap**2+seam*Math.max(0,gap-7)**2
     if(!best||value<best.cost)best={cost:value,end:keys.at(-1),from,t,keys}
    }
    options.push(best)
   }
   row=options
  }
  let node=row.reduce((a,b)=>a.cost<b.cost?a:b)
  while(node.from){
   path.unshift({lead:node.t,keys:node.keys})
   node=node.from
  }
  if(id===7){
   // Ripple through the actual sounding register, turning at its banks.
   // Preserve the rhythm and each group’s interval sizes. Choose the
   // direction by the available headroom and the next held arrival.
   for(const [i,s] of this.score.entries()){
    if(!['涟漪','汇流','奔流','飞瀑'].includes(s.title))continue
    const part=path[i],z=c.voices[part.lead],[lo,hi]=River.range(z)
    const scale=[]
    for(let n=lo;n<=hi;n++)if([0,2,5,7,9].includes(n%12))scale.push(n)
    const incoming=path[i-1].keys.at(-1),arrival=path[i+1].keys[0]
    const entry=scale.reduce((j,k,n)=>Math.abs(k-incoming)<Math.abs(scale[j]-incoming)?n:j,0)
    const steps=k=>Math.floor(k/12)*5+[0,2,5,7,9].indexOf(k%12)
    let at=entry,dir=s.title==='飞瀑'||entry>scale.length*.65?-1:1
    for(let j=0;j<s.line.length;j+=3){
     const reach=Math.abs(steps(s.line[j+1].k)-steps(s.line[j].k))
     if(j+3===s.line.length&&Math.abs(arrival-scale[at])>4)dir=Math.sign(arrival-scale[at])
     if(scale[at+dir*reach]===undefined)dir=-dir
     // A small neighbour anticipates every other splash.
     const anticipation=j%6===3&&scale[at-dir]!=null
     part.keys[j]=scale[anticipation?at-dir:at]
     part.keys[j+1]=scale[at+dir*reach]
     at+=dir
     part.keys[j+2]=scale[at]
    }
    const last=path[i-1].keys
    if(part.keys.length===last.length&&part.keys.every((k,n)=>last[n]===k)){
     const peak=scale.indexOf(part.keys[1])
     part.keys[1]=scale[peak+Math.sign(entry-peak)]
    }
   }
  }
  this.route={score:this.score,key,path}
  return path
 }
 compose(serial){
  const c=this.cfg,s=this.score[serial],{section,title,power,length,start,exact}=s
  const melodic=[0,1,2].filter(t=>this.audible(t)&&(!c.free||t!==c.live)&&River.melodic(c,t))
  const path=this.registers(melodic)
  const {lead,keys}=path[serial]
  const story={section,title,power,start,total:this.score.at(-1).start+this.score.at(-1).length}
  // Store the cue with the phrase so loop, capture, seek and export agree.
  if(serial+1<this.score.length){
   story.cue={t:path[serial+1].lead,keys:path[serial+1].keys.slice(0,2)}
  }
  const phase=[0,0,1,2,3][section]
  const events=s.line.map(({a,b},i)=>{
   const curve=Math.sin(Math.PI*(i+.35)/s.line.length)
   const sway=c.origin===10&&c.fidelity!==0?([0,4,8].includes((start+a)%14)?11:b-a===1?-12:i===1?-8:0):title==='错步'?(a%8===0?8:b-a>=2?5:-9):a%4===0?4:0
   const style=c.fidelity===0?0:c.origin,z=c.voices[lead]
   const weight=style===8&&z===5?(a%8===0?1.06:b-a===1?.7:.89):
    style===5&&z===4?.88:style===6&&z===5?.92:1
   const v=Math.min(125,Math.round(weight*power*(83+15*curve+sway)))
   return {t:lead,a,b,k:keys[i],v}
  })
  const ref=exact&&c.origin&&c.fidelity!==0?
   {subject:c.origin,turn:0,...(c.fidelity===100&&serial!==13?{origin:c.origin}:{})}:{source:c.offset}
  return this.arrange({phase,events,lead,length,serial,story,...ref})
 }
 next(){
  const c=this.cfg,idx=this.seq,phase=Math.floor(idx/2)%4
  let hash=(c.seed+Math.imul(idx+1,0x9e3779b1))>>>0
  const random=()=>{hash=(Math.imul(hash,1664525)+1013904223)>>>0;return hash/4294967296}
  const pool=[0,1,2,3].filter(t=>this.audible(t)&&(!c.free||c.live!==t))
  const f=c.fidelity??70
  const borrowed=i=>i<=0?0:Math.max(1,Math.round(i*f/100))
  const quote=qin[c.origin]&&f>0&&borrowed(idx+1)>borrowed(idx)
  if(this.fixed)this.current=this.fixed
  else if(this.score)this.current=this.compose(idx)
  else{
   let source=c.offset,turn=0,lead,length,line
   if(quote){
    const voices=pool.filter(t=>River.melodic(c,t))
    if(!voices.length)voices.push(0)
    turn=this.quoted%Math.min(voices.length,([0,3,2,4][c.origin]??3))
    lead=voices[((c.first??0)+turn)%voices.length]
    length=0
    line=River.model(c,this.source,this.quoted).map(([k,t])=>[length,length+=t,k,94])
    length+=c.origin===3?8:4
   }else{
    // Use the same pentatonic collection for the material between quotes.
    const shift=c.origin?5:0
    if(idx){
     source=(c.offset+idx)%this.source.length
     if(phase===3&&idx%2===0&&random()*100<c.memory)source=c.offset
     else if(random()*100<c.variation+24||source===this.previous){
      // Prefer a small step across the seam. Never get stuck on one cell.
      let best=-Infinity
      for(let j=0;j<this.source.length;j++){
       if(j===this.previous)continue
       const distance=Math.abs(this.source[j][0][2]-24+shift-this.landing)
       const rank=random()*(5+c.variation*.1)-distance*.66-(this.recent.includes(j)?7:0)
       if(rank>best){source=j;best=rank}
      }
     }
    }
    const selected=this.s.plan(hash,phase,c.density,c.variation,c.ornament,c.memory,this.source[source].length,idx?-1:c.lead)
    lead=pool.includes(selected)&&River.melodic(c,selected)?selected:pool.find(t=>River.melodic(c,t))??0
    line=this.source[source].map(([a,b,k,v])=>[a,b,k-24+shift,v])
    // Flow can carry the last interval pair across a seam, in the new
    // rhythm. Keep the new phrase's own ending and complete quotes intact.
    if(idx&&this.seam&&source!==c.offset&&random()*100<25+c.variation*.6){
     const scale=[0,2,4,7,9],root=48+shift
     const degree=k=>Math.floor((k-root)/12)*5+scale.indexOf((k-root+120)%12)
     const pitch=d=>root+Math.floor(d/5)*12+scale[(d%5+5)%5]
     const anchor=degree(line[0][2])
     const n=Math.min(3,line.length-2)
     for(let i=1;i<n;i++){
      const delta=degree(this.seam[i])-degree(this.seam[0])
      const target=anchor+Math.max(-3,Math.min(3,delta))*(phase===2?-1:1)
      line[i][2]=pitch(target)
     }
    }
    if(f&&c.origin&&this.seam){
     // Apply the title's gesture to the connecting phrases in Flow.
     // Keep the seed cell and the integer transport grid.
     const reg=[48,50,53,55,57,60,62,65,67,69,72,74,77,79,81]
     const index=k=>reg.reduce((best,p,j)=>Math.abs(p-k)<Math.abs(reg[best]-k)?j:best,0)
     const first=index(line[0][2])
     const last=index(this.landing)
     if(c.origin===1)line[0][2]=River.reading(1)[0]
     if(c.origin===2){
      line[0][2]=reg[last]
      const other=pool.find(t=>t!==this.current?.lead&&River.melodic(c,t))
      if(lead===this.current?.lead&&other!=null)lead=other
     }
     if(c.origin===3)for(let j=0;j<line.length;j++)
      line[j][2]=reg[Math.max(0,Math.max(first,5)-Math.floor((j+1)/2))]
     if(c.origin===4)for(let j=1;j<line.length;j++){
      const before=index(line[j-1][2])
      line[j][2]=reg[before+Math.sign(index(line[j][2])-before)]
     }
     if(c.origin===5)line.at(-1)[2]=line[0][2]=reg[Math.max(5,last)]
     if(c.origin===6)line.at(-2)[2]=reg[Math.min(14,index(line.at(-1)[2])+1)]
     if(c.origin===10){
      // A paired attack interrupts the connecting material in Flow.
      let at=0
      const key=line[0][2]
      line=line.map(([,b,k,v],j)=>{
       const t=[2,2,4,2,2,2][j%6]
       return [at,at+=t,j<2?key:k,j===1?73:v]
      })
     }else if(c.origin>=7){
      let at=0
      const lilt=[[3,3,2],[2,3,3],[3,2,3]][idx%3]
      line=line.map(([,b,k,v],j)=>{
       const t=c.origin===7?(phase===2?1:j%3===2?3:2):
        c.origin===8?lilt[j%3]:j%3===0?4:2
       return [at,at+=t,k,v]
      })
     }
    }
    length=Math.min(32,Math.ceil((line.at(-1)[1]+1)/4)*4)
    this.previous=source
    this.recent=[source,...this.recent.slice(0,2)]
   }
   this.seam=line.slice(-3).map(e=>e[2])
   this.landing=line.at(-1)[2]
   const patch=c.voices[lead],shift=River.quoteShift(line.map(e=>e[2]),patch)
   const events=line.map(([a,b,k,v],i)=>{
    const arc=Math.sin(Math.PI*(i+.3)/line.length)
    const phrasing=(.92+.11*arc+(i===line.length-1?-.06:0)+random()*.055)*(phase===3 ? .91 : 1)
    return {t:lead,a,b,k:River.fit(k+shift,patch),v:Math.min(121,Math.round(v*phrasing))}
   })
   const q={phase,events,lead,length,offset:this.flowStep,serial:idx,...(quote?{subject:c.origin,turn,...(f===100?{origin:c.origin}:{})}:{source})}
   this.current=this.arrange(q)
  }
  if(!this.score)this.flowStep=(this.current.offset??0)+this.current.length
  if(this.running&&this.current.subject)this.quoted++
  this.present()
  this.seq++
 }
 present(){
  this.focus=River.focus(this.current,this.cfg)
  this.send({plan:this.current,seq:this.current.serial??0,playing:this.running,listening:this.pending})
 }
 // The lower line stays in place while the upper partial and vowel move.
 // The step offset belongs to the whole score, even across odd-length phrases.
 static bed(c,t){
  if(c.palette===1&&t===1||c.palette===2&&t===2)return 'drone'
  if(c.palette===2&&t===1)return 'reed'
  if(c.palette===2&&t===3)return 'drum'
  return ''
 }
 static melodic(c,t){
  return t<(c.size??4)&&!River.bed(c,t)&&c.voices[t]!==12
 }
 // Put each inhale under a foreground attack. Sometimes the pluck
 // comes before the next exhale, sometimes the wind enters with it.
 xunLine(result,t,end,stage){
  const {serial,events,story}=result,c=this.cfg
  const gap=Math.max(1,Math.round(c.bpm/55))
  // Leave a real rest even if this phrase is pinned and played on repeat.
  const moon=c.origin===5&&c.fidelity!==0&&story?.title==='悬月'
  const start=moon?gap+1+(serial+c.seed)%2:serial===0||(serial+(c.seed>>>7))%3===0?gap:0
  const finish=end-gap
  const limit=Math.round(7*c.bpm/15)
  const count=Math.max(1,Math.ceil((finish-start+gap)/(limit+gap)))
  const attacks=events.filter(e=>e.t===result.lead).map(e=>e.a)
  const root=c.origin?41:48
  const fifth=c.origin?48:43
  let a=start
  for(let j=0;j<count;j++){
   const remain=count-j
   const target=a+Math.round((finish-a+gap)/remain)
   const nearby=attacks.filter(n=>Math.abs(n-target)<=2&&n-a-gap>=4&&finish-n>=4)
   const b=remain===1?finish:(nearby.sort((u,v)=>Math.abs(u-target)-Math.abs(v-target))[0]??target)-gap
   const lift=stage>=1&&stage<=3&&(serial+j+(c.seed%5))%5===2
   const v=Math.round([84,94,98,104,85][stage]+(c.density-50)*.16-j*3)
   events.push({t,a,b,k:lift?fifth:root,v,role:'drone',breath:true})
   a=b+gap
  }
 }
 shapeXun(t,h){
  const u=Math.max(0,Math.min(1,(this.grid-this.tick/this.span-h.start)/(h.end-h.start)))
  // Settle after the attack, swell gently, thin to air before lifting.
  const level=Math.round(108+15*Math.sin(Math.PI*u)-60*Math.pow(u,4))
  if(level!==h.level){this.s.xun_breath(t,level);h.level=level}
 }
 // Change the matouqin bow near a melodic attack.
 bowedLine(result,t,end,stage){
  const c=this.cfg,{events,serial,mode}=result
  const duration=3.7*(stage===3 ? .78 : 1)*(mode===1?1.09:1)
  const strokes=Math.max(1,Math.ceil(end*15/c.bpm/duration))
  const attacks=events.filter(e=>e.t===result.lead).map(e=>e.a)
  const root=c.origin===10&&c.fidelity!==0?48:c.origin?41:36
  const phase=(serial+(c.seed>>>8))%6
  let a=0
  for(let j=0;j<strokes;j++){
   const target=Math.round(end*(j+1)/strokes)
   const near=attacks.filter(i=>i>a+2&&end-i>=3&&Math.abs(i-target)<=1)
   const b=j+1===strokes?end:near[0]??target
   const lift=stage>0&&stage<4&&(phase+j)%3===1
   const k=root+(lift?12:stage===0||stage===4||phase<2?0:7)
   const v=Math.round(85+[0,7,9,14,2][stage]+(c.density-50)*.15-(j%2)*5)
   const harmonic=lift&&stage===2&&phase===1
   events.push({t,a,b,k,v,role:'drone',bow:true,contact:harmonic?48:0})
   a=b
  }
 }
 shapeBow(t,h){
  const u=Math.max(0,Math.min(1,(this.grid-this.tick/this.span-h.start)/(h.end-h.start)))
  const arc=Math.sin(Math.PI*u)
  const pressure=Math.round(44+47*arc)
  const vibrato=Math.round(14*arc*Math.min(1,4*u))
  if(h.pressure!==pressure){this.s.gesture(t,2,pressure);h.pressure=pressure}
  if(h.vibrato!==vibrato){this.s.gesture(t,1,vibrato);h.vibrato=vibrato}
 }
 rawapLine(result,t,end,stage,start){
  const c=this.cfg,{events,mode,serial,story}=result
  const root=c.origin?41:36
  const pulse=c.palette===2
  const role=pulse?'reed':'drone'
  const level=(.71+.38*River.tension(result,end/2))*(.78+Math.min(c.density,80)*.003)
  const hit=(a,b,k,v)=>events.push({t,a,b,k,v:Math.round(v*level),role,pluck:true})
  if(!pulse){
   // Space the plucks around the upper line. Let the final tonic decay.
   hit(0,Math.min(end,6),root,97)
   if(!stage||story&&serial>=28||c.density<20)return
   const sustain=events.find(e=>e.t===result.lead&&e.a>=5&&e.b-e.a>=3)
   const a=Math.max(6,(sustain?.a??Math.floor(end*.57))+1)
   if(a+1<end)hit(a,Math.min(end,a+4),root+((serial+c.seed)%3?7:12),82)
   return
  }
  // Count from the start of the piece. Syncopation moves against the drum
  // across the boundaries of consecutive phrases.
  const pattern=mode===1?[0,6,10]:mode===2?[0,3,6,10,14]:[0,5,8,11,14]
  const notes=[]
  for(let a=0;a<end;a++){
   const clock=start+a,beat=clock%16,bar=Math.floor(clock/16)
   const turn=(bar+(c.seed>>>5))%4
   if(story&&serial===29){if(!a)notes.push([a,root,78]);break}
   if(story&&(serial===17||serial===23)&&a>=end-4)continue
   const tension=River.tension(result,a)
   const pickup=tension>.74&&beat===13&&c.density>=45
   // Keep the tonic on the downbeat. Add the upper response gradually.
   if(beat===14&&tension<.45||beat===10&&tension<.28)continue
   if(!pattern.includes(beat)&&!pickup)continue
   if((stage===0||stage===4||c.density<28)&&beat%2)continue
   if(turn===3&&beat>=12&&stage!==3)continue
   const accent=(clock+(c.seed>>>6))%((c.seed&1)?5:7)===0
   const offset=beat===0?0:pickup?9:beat===14?7:beat>=8&&(turn===1||accent)?12:beat%4===0?0:7
   notes.push([a,root+offset,beat===0?106:pickup?64:accent?99:beat%4===0?94:82])
  }
  for(const [j,[a,k,v]] of notes.entries()){
   const next=notes[j+1]?.[0]??end
   hit(a,Math.min(next,a+(v>90?4:2)),k,v)
  }
 }
 // Two short groups and a long one. The drum gathers weight in
 // stages, with close strokes only just before the cut. The bass
 // plucks in the spaces and echoes the last melodic pitch class.
 guanglingPulse(q,reed,drum,end,stage,start,weight){
  const c=this.cfg,{events,story,serial,mode}=q
  const strikes=events.filter(e=>!e.role),at=new Set(strikes.map(e=>e.a))
  if(story&&[0,17,23,28,29].includes(serial))return
  const hit=(t,a,len,k,v,role)=>events.push({t,a,b:Math.min(end,a+len),k,
   v:Math.min(125,Math.round(v*weight*1.12)),role,...(c.voices[t]===33?{pluck:true}:{})})
  const drive=stage===3&&(!story||serial<22)
  for(let a=0;a<end;a++){
   const tick=(start+a)%14,bar=Math.floor((start+a)/14)
   const turn=(bar+(c.seed>>>9))%4
   const roll=drive&&c.density>=40&&turn%2===0&&tick>=12
   if(drum!=null&&(tick===0||stage>0&&stage<4&&
      (tick===8||tick===4&&(stage>=2||turn===1)||roll))){
    hit(drum,a,roll?1:2,tick===0?40:43,tick===0?114:roll?70:tick===8?102:82,'drum')
   }
   if(reed==null||at.has(a)||story&&serial===21)continue
   const taps=stage===0||stage===4||c.density<25?[6]:
    mode===1?[2,10]:mode===3?[6,9,12]:drive?[1,3,6,9,11]:[2,6,10]
   if(!taps.includes(tick))continue
   const key=strikes.findLast(e=>e.a<=a)?.k??48
   const echo=36+key%12
   hit(reed,a,Math.min(2,14-tick),tick<=3?36:tick===6?43:echo,turn===1?93:78,'reed')
  }
 }
 layers(result,available){
  const c=this.cfg,{events,length,story,serial,mode}=result
  const root=c.origin?41:36
  const start=story?.start??result.offset??0
  const stage=story?.section??[1,2,3,4][result.phase]
  const end=story&&serial===29?events.at(-1).b:length
  const power=.66+.43*River.tension(result,end/2)
  const pulse=c.palette===2
  const weight=power*(.55+Math.min(c.density,80)*.006)
  const track=kind=>available.find(t=>River.bed(c,t)===kind)
  const add=(t,a,b,k,v,role)=>events.push({t,a,b,k,v:Math.min(126,Math.round(v*weight)),role})
  const joy=c.origin===8&&c.fidelity!==0&&pulse
  const silent=joy&&story&&(serial===13||serial===21)
  const martial=pulse&&c.origin===10&&c.fidelity!==0
  if(martial&&story&&[0,17,23,28,29].includes(serial))return
  const low=track('drone')
  const bass=joy&&story&&c.voices[low]===53&&(serial<3||serial>=27)?null:low
  if(bass!=null&&c.voices[bass]===20)this.xunLine(result,bass,end,stage)
  else if(bass!=null&&c.voices[bass]===39)this.bowedLine(result,bass,end,stage)
  else if(bass!=null&&c.voices[bass]===33)this.rawapLine(result,bass,end,stage,start)
  else if(bass!=null&&!(story&&c.origin===9&&c.fidelity!==0&&serial>=28&&c.voices[bass]===35)){
   // Reuse a single open gate between phrases. End the last tone with
   // the soloist, leaving the final four steps for room decay.
   const k=root+(c.voices[bass]===53&&root===36?12:0)
   // The initial velocity lasts for the entire tie. Keep it independent
   // of which chapter the listener starts from, including the quiet intro.
   events.push({t:bass,a:0,b:end,k,v:Math.round(79+Math.min(c.density,80)*.28),role:'drone'})
  }
  if(!pulse)return
  if(story&&c.origin===13&&c.fidelity!==0){
   const block=track('drum'),ruan=track('reed')
   if(serial===0||serial===17||serial===23||serial>=28)return
   for(let a=0;a<end;a++){
    const grid=start+a,beat=grid%8,answer=(grid>>3)&1
    const pickup=answer&&c.density>=35&&((grid>>4)+c.seed)%3!==0
    if(block!=null&&serial>=3&&(!beat&&!pickup||beat===4&&!answer||beat===7&&pickup))
     add(block,a,a+1,beat?43:40,beat===7?68:beat?79:95,'drum')
    if(ruan!=null&&(beat===2||beat===6&&answer)&&!events.some(e=>e.t===result.lead&&e.a===a))
     add(ruan,a,Math.min(a+2,end),River.fit(root+(beat===2?7:12),c.voices[ruan]),75,'reed')
   }
   return
  }
  if(martial)return this.guanglingPulse(result,track('reed'),track('drum'),end,stage,start,weight)
  if(silent)return
  const reed=joy&&story&&(serial<3||serial>=25)?null:track('reed')
  const drum=joy&&story&&(serial<2||serial>=26)?null:track('drum')
  const rawap=reed!=null&&c.voices[reed]===33
  if(rawap)this.rawapLine(result,reed,end,stage,start)
  // Only the drum and anchor notes share a bar. A second accent rotates
  // every five or seven sixteenths. Dense playing masks quieter pickups.
  const cycle=(c.seed&1)?5:7
  const phase=(c.seed>>>6)%cycle
  const busy=new Set(events.filter(e=>e.t===result.lead).map(e=>e.a))
  const accents=mode===1?[0,6,12]:mode===2?[0,3,6,10,14]:[0,3,6,8,11,14]
  for(let a=0;a<end;a++){
   const grid=start+a,step=grid%16,bar=Math.floor(grid/16)
   const fade=story&&serial>=27
   const breakbeat=story&&(serial===17||serial===23)
   const hit=step%4===0
   if(drum!=null&&hit&&!breakbeat&&!fade&&
      (stage!==0||serial>0&&step%8===0)&&(stage!==4||step%8===0)){
    add(drum,a,Math.min(end,a+3),step===0?40:43,(step===0?111:95)*(joy?(serial<9?1.09:1.16):1),'drum')
   }
   if(reed==null||rawap||story&&serial===29)continue
   const energy=River.tension(result,a)
   const accent=(grid+phase)%cycle===0
   const strong=step===0||step===6||step===12&&mode===1
   const level=energy*(.62+Math.min(80,c.density)/160)
   const pattern=accents.includes(step)&&(strong||level>(step>=12 ? .54 : step%2 ? .34 : .24))
   const extra=accent&&level>.44&&!busy.has(a)&&!hit
   if(!pattern&&!extra)continue
   if((stage===0||fade||c.density<24)&&step%2===1)continue
   if(breakbeat&&a>=end-4)continue
   const k=root+(step!==0&&(bar%4===3&&step>=8||accent&&energy>.52)?7:0)
   const v=step===0?99:extra&&!pattern?59:accent?95:busy.has(a)?67:81
   // A moving pickup may precede a regular accent by a single tick.
   const prev=events.findLast(e=>e.t===reed)
   if(joy){
    // Put the offbeat between plucks. Keep the drum on the global grid.
    const at=busy.has(a)?a+1:a
    const space=story?(serial>=15&&serial<=20?3:5):(stage===3?3:5)
    if(at>=end||busy.has(at)||prev&&at-prev.a<space)continue
    add(reed,at,Math.min(end,at+2),k,v*1.16,'reed')
    continue
   }
   if(prev&&prev.b>a)prev.b=a
   add(reed,a,Math.min(end,a+(extra?1:2),a+4-step%4),k,v,'reed')
  }
 }
 colour(t,role){
  const c=this.cfg,z=c.voices[t]
  const at=(this.current.story?.start??this.current.offset??0)+this.pos-1
  const energy=River.tension(this.current,this.pos-1)
  // Incommensurate slow cycles avoid restarting the breath at each bar.
  const wave=Math.sin(at*Math.PI/37+(c.seed%31)*.2)
  const breath=Math.sin(at*Math.PI/53)
  if(role==='drone'&&z===53){
   // The SiZhu engine slews K1/K3 and interpolates K2 between harmonics.
   const motion=.68*wave+.32*Math.sin(at*Math.PI/13)
   const partial=[4,5,6,8,9,10,12][Math.max(0,Math.min(6,
    Math.round(.48+3.8*energy+motion*(.75+c.variation*.012))))]
   this.s.gesture(t,0,Math.round(46+43*energy+9*wave))
   this.s.gesture(t,1,(partial-4)*10)
   this.s.gesture(t,2,Math.round(60+18*energy+31*breath))
  }else if(z===41){
   // Lusheng K4 mixes a fifth inside the same voice.
   const depth=6+80*energy
   this.s.gesture(t,3,Math.max(0,Math.round(depth+15*wave)))
   this.s.gesture(t,2,Math.round(32+9*wave))
   this.s.gesture(t,1,Math.round(7+5*wave))
  }else if(z===33){
   this.s.gesture(t,2,at%4===0?104:73)
  }else if(role==='drone'&&![20,39].includes(z)){
   // Small breath oscillation for sustained sheng-family reeds.
   this.s.gesture(t,1,Math.round(6+6*energy+5*wave))
  }else if(role==='reed'&&z===52){
   const space=this.current.events.some(e=>e.t===this.current.lead&&e.a===this.pos-1)?0:1
   this.s.gesture(t,1,Math.round(38+30*energy+28*wave+6*space))
   this.s.gesture(t,2,Math.round(48+26*energy+22*breath))
  }
 }
 arrange(q){
  const c=this.cfg,{phase,lead,length,serial=0}=q
  const line=q.events.filter(e=>e.t===lead)
  if(!line.length)return q
  const events=line.slice(),last=line.at(-1)
  const scene=c.scene??0
  // The orchestration, handoff and phrase clocks have different periods.
  const cycle=(serial+(c.seed>>>5))%5
  const texture=[[1,1,3,2,1],[2,2,1,2,3],[3,1,3,1,2]][scene]
  // Hold a texture across a question and its reply. Thicken at the crest.
  const mode=c.weave||(q.story?(serial<3||serial>=26?1:serial>=18&&serial<23?2:
   texture[(Math.floor(serial/2)+(c.seed>>>5))%5]):texture[cycle])
  const lag=(serial+(c.seed>>>12))%3
  const quiet=phase===3, section=q.story?.section
  const style=c.fidelity===0?0:c.origin
  const reserve=style===4 ? .62 : style===5 ? .68 : style===9 ? .76 : 1
  const density=c.density*reserve*(q.story ? .35+1.13*River.tension(q,length/2) : 1)
  let hash=(c.seed^Math.imul(serial+1,0x85ebca6b))>>>0
  const rnd=()=>{hash=(Math.imul(hash,1664525)+1013904223)>>>0;return hash/4294967296}
  // A small push through the middle and a release before the next breath.
  // Normalise to the original length so a loop or WAV never loses time.
  const flex=(mode===2 ? .042 : mode===3 ? .078 : .060)*(.82+rnd()*.36)
  const pulse=Array.from({length},(_,i)=>1+flex*(Math.cos(2*Math.PI*(i+1)/length)+
    (i===last.a ? .7 : 0)+(i>=last.b?-.65:0))+(mode===2?(i%2?-.022:.022):0))
  if(style===8)for(let i=0;i<length;i++)pulse[i]+=[.018,0,-.035,.035,0,-.03,.024,-.012][i%8]
  // Give the last sustained note time by borrowing a little from the
  // preceding motion. The duration of the entire phrase stays exact.
  if(q.story&&[8,13,17,23,27,28,29].includes(serial)){
   for(let i=0;i<length;i++)pulse[i]+= .085*(i/length)**3
  }
  const mean=pulse.reduce((a,b)=>a+b)/length
  for(let i=0;i<length;i++)pulse[i]/=mean
  if(c.palette===2)pulse.fill(1)
  const result={...q,events,pulse,mode}
  let available=[0,1,2,3].filter(t=>t!==lead&&this.audible(t)&&(!c.free||t!==c.live))
  if(c.palette&&density){
   this.layers(result,available)
   if(c.origin===11&&c.fidelity!==0&&q.story&&c.palette===1&&available.includes(3)&&c.voices[3]===12){
    if([2,8,14,22,28].includes(serial)){
     const a=line.at(-1).a
     events.push({t:3,a,b:length,k:serial===22?60:53,v:58,role:'answer'})
    }
    available=available.filter(t=>t!==3)
   }
   available=available.filter(t=>!River.bed(c,t))
   if(!available.length||c.palette===2)return result
  }
  if(!available.length||!density||q.story&&(serial===0||serial===29))return {...result,mode:0}
  const support=available.includes(3)&&(q.story||c.voices[3]===12)
  const pool=available.filter(t=>!support||t!==3)
  if(q.story&&(section===0||serial>=27))pool.splice(1)
  const base=e=>e.k-(River.range(c.voices[lead])[2]>=65?12:0)
  const pluck=t=>t===0||[10,12].includes(c.voices[t])
  const pick=order=>order.find(t=>pool.includes(t))??pool[0]
  const silk=pick(lag===1?[3,1,0,2]:[1,3,0,2])
  const point=pick(lag===2&&pluck(3)?[3,0,2,1]:[0,2,3,1])
  const partner=pick(q.subject===2?[((c.first??0)+1-q.turn)%4,1,0,2,3]:
   [[2,0,1,3],[0,1,3,2],[1,3,2,0]][lag])
  const step=Math.max(2,Math.round(c.bpm/31))+(style===5?2:style===4?1:0)
  const budget=Math.min(1,density/60)
  const free=(t,a,b)=>!events.some(e=>e.t===t&&e.b>a&&e.a<b)
  const put=(t,a,b,key,power,role)=>{
   a=Math.max(0,a);b=Math.min(length,b)
   if(b<=a||!free(t,a,b))return false
   if(c.voices[t]===12&&events.some(e=>e.t===t))return false
   const z=c.voices[t],[low,,centre]=River.range(z)
   let k=River.fit(key,z)
   if(k>centre+7&&k-12>=low)k-=12
   // Leave the central register to the line when colours meet.
   if(centre<65&&k>=63&&k-12>=low&&role==='hold')k-=12
   if(events.some(e=>e.role&&e.a===a&&e.k===k))return false
   const scale=(quiet ? .88 : 1)*(.74+.26*budget)*(c.voices[t]===12 ? .68 : 1)
   const balance=style===6&&z===5?.69:style===2&&z===2?.83:1
   const v=Math.round((power+rnd()*7)*scale*balance)
   events.push({t,a,b,k,v,role})
   return true
  }
  const pitchAt=a=>base(line.findLast(e=>e.a<=a)??line[0])
  // Voice four is a chair, not a family. Spare bells for structural accents,
  // stagger plucked attacks, and sustain only consonant tones under the line.
  if(support){
   const z=c.voices[3]
   if(z===12){
    if(q.story?[3,9,18,21,24].includes(serial):serial%8===0)
     put(3,0,Math.min(length,4),base(line[0]),64,'bell')
   }else if(style===7&&z===11){
    if(density>15&&[10,12,15,16,18,20,21,22].includes(serial)){
     const a=Math.max(1,line[Math.floor(line.length/2)].a)
     put(3,a,a+2,pitchAt(a),serial===22?64:53,'pluck')
    }
   }else if(section>0&&serial<27&&(section===3||density>15&&serial%3!==1)){
    if([6,10,11].includes(z)){
     const gap=section===3?3:5
     for(let a=1;a<last.b-1;a+=gap)
      put(3,a,a+2,pitchAt(a),section===3?57:47,'pluck')
    }else{
     const a=z===26?Math.floor(last.b*.6):section===3?0:1
     const key=pitchAt(a)
     const cross=line.find(e=>e.a>a+1&&[1,2,10,11].includes(Math.abs(base(e)-key)%12))
     const b=Math.min(cross?.a??last.b,a+(z===26?5:10))
     if(b-a>=2)put(3,a,b,key,section===3?62:49,z===26?'echo':'hold')
    }
   }
  }
  if(!pool.length)return result
  const pause=q.story&&[8,17,23,28].includes(serial)?2:quiet&&serial%2?2:(cycle===1||lag===1||density<25?1:0)
  const end=length-Math.min(pause,length-last.b)
  const notes=[...new Set(line.map(base))]
  // Draw countermotion from the same phrase. Never force a close
  // dissonance when the line is sparse or keeps returning to one pitch.
  const response=(key,ref)=>{
   const near=notes.filter(n=>[3,4,5,7,8,9].includes(Math.abs(n-key)%12))
   return near.sort((a,b)=>Math.abs(a-ref)-Math.abs(b-ref))[0]??key
  }
  // An incoming player hints at the next phrase over the outgoing long
  // note. Leave the structural pauses clear and avoid close clashes.
  const cue=q.story?.cue
  let handoff=false
  if(cue&&pool.includes(cue.t)&&density>=16&&serial<27&&![8,17,23].includes(serial)&&
     (mode===3||[3,9,13,21,24].includes(serial))&&end-last.a>=4){
   const room=end-last.a-1
   const n=Math.min(2,Math.floor(room/2),cue.keys.length)
   const entry=end-Math.min(room,n*step+1)
   for(let j=0;j<n;j++){
    const a=entry+Math.floor(j*(end-entry)/n)
    const b=entry+Math.floor((j+1)*(end-entry)/n)
    const k=cue.keys[j]
    const distance=Math.abs(k-base(last))%12
    if(a<last.b&&[1,2,10,11].includes(distance))continue
    if(put(cue.t,a,b,k,49+j*8,'cue'))handoff=true
   }
  }
  if(style===3&&density>=20&&(!q.story||q.story.title==='雁阵')){
   // Narrow the distance between followers as the flock gathers.
   pool.forEach((t,j)=>{
    for(let i=0;i<line.length;i+=3){
     const a=line[i].a+(section===3?2+j*2:3+j*3)
     if(a<=last.a-2)put(t,a,a+2,base(line[i]),57-6*j,'flight')
    }
   })
  }
  if(style===3&&q.story?.title==='雁阵'&&density>=20)return result
  if(style===9&&q.story&&[11,23,27,28].includes(serial))return result
  if(style===9&&density>=18){
   // A delayed shadow ties the two sound planes together.
   const a=Math.max(1,Math.floor(last.a/2))
   put(silk,a,Math.min(end,a+8),pitchAt(a),45,'mist')
  }
  if(style===7&&density>=25&&(!q.story||section===2||section===3)){
   for(let i=1;i<line.length;i+=3){
    const a=line[i].a+1
    put(pool[Math.floor(i/3)%pool.length],a,a+2,base(line[i]),51,'ripple')
   }
  }
  // At the crest give the other players a broad outline of the rapid figure.
  if(section===3&&serial<23&&density>=30&&![1,3,4,5,9].includes(style)){
   for(const [j,t] of pool.entries()){
    for(let a=j*2;a<last.b-1;a+=6)
     put(t,a,a+(pluck(t)?2:4),pitchAt(a),61,'tutti')
   }
  }
  // Start with the space AFTER the last attack. The soloist still rests.
  // Pass the last contour to another player, sometimes answering early.
  const room=end-last.a
  const gap=length-last.b
  if(!handoff&&gap>0&&room>=3){
   const contour=line.map(base).filter((k,i)=>!i||k!==base(line[i-1]))
   const style=(cycle+lag+mode+(c.seed%7))%4
   const leadOut=mode===3?Math.min(step,Math.floor((last.b-last.a)/2)):0
   const entry=Math.max(last.a+1,Math.min(last.b-leadOut,end-step))
   const space=end-entry
   const count=Math.max(1,Math.min(contour.length,4,Math.round(space/step)+(mode===2&&space>=4?1:0)))
   const cell=style===0?contour.slice(-count):
    style===1?contour.slice(0,count):
    style===2?contour.slice(-count).reverse():
    contour.slice(Math.max(0,Math.floor((contour.length-count)/2))).slice(0,count)
   // A short pickup, a longer arrival, or a reply in the opposite direction.
   let a=entry
   for(let i=0;i<cell.length;i++){
    const left=cell.length-i
    const lilt=i===0&&space>=cell.length*2?[0,-1,1,-1][style]:0
    const b=left===1?end:Math.min(end-left+1,a+Math.max(1,Math.round((end-a)/left)+lilt))
    const key=cell[i]
    const t=mode===2&&i%2===0&&cell.length>1?point:partner
    const clash=a<last.b&&Math.abs(key-base(last))%12<=2
    put(t,a,b,clash?response(base(last),key):key,(mode===3?68:59)-(i?i*3:0),'answer')
    a=b
   }
  }
  // While a note hangs in the air or the line breathes, let a second
  // colour take the pulse. Interlocking attacks can change hands.
  for(let i=0;i<line.length;i++){
   const e=line[i],next=line[i+1]?.a??end
   const span=next-e.a
   if(span<=step+1)continue
   const key=base(e),other=response(key,base(line[i-1]??last))
   const spacing=mode===2?step:step+1
   let j=0
   for(let a=e.a+spacing;a<next-1;a+=spacing,j++){
    if(events.some(x=>(x.role==='answer'||x.role==='cue')&&x.a<=a+1&&x.b>a-1))break
    const t=(mode===2&&j%2||j%3===2)?silk:point
    const b=Math.min(next,a+spacing+(pluck(t)?0:1))
    const target=free(t,a,b)?t:partner
    put(target,a,b,j%2?key:other,mode===2?63:55,'fill')
   }
  }
  // Let the last echoes thin to one response before the solo cadence.
  if(q.story&&serial>=27)return result
  // A slower, simplified version of the contour supports the busier line.
  // At higher density, punctuate its offbeats instead of doubling every note.
  const anchors=style===5?[.2]:style===4?[.32]:mode===1?[0,.39,.69]:mode===2?[.07,.55]:[.15,.59]
  for(const [j,at] of anchors.entries()){
   if((j||density<25)&&rnd()>budget+.08)continue
   const a=Math.round(at*last.b)+(j===0&&mode===1?1:0)
   const b=Math.min(last.b,a+(mode===1?step*2+1:step+1))
   const key=pitchAt(a)
   const pitch=j===0||mode===1?key:response(key,pitchAt(Math.max(0,a-step)))
   // Release a held note before it rubs against a sustained neighbour.
   const cross=line.find(e=>e.a>a+1&&e.a<b&&e.b-e.a>=2&&[1,2,10,11].includes(Math.abs(base(e)-pitch)%12))
   if(b-a>=2)put(silk,a,cross?.a??b,pitch,mode===1?56:48,'hold')
  }
  const skip=mode===2?2:3
  if(density>=32)for(let i=lag%skip;i<line.length-1;i+=skip){
   const e=line[i],a=e.a+1
   if(a>=last.a||e.b-e.a<2||rnd()>(mode===2 ? .26 : .03)+density/100)continue
   const t=mode===2&&i%4<2?partner:point
   const b=Math.min(last.a,a+(pluck(t)?2:3))
   if(events.some(x=>x.role&&x.a===a))continue
   put(t,a,b,base(e),mode===2?57:47,'link')
  }
  return result
 }
 audible(t){return t<(this.cfg.size??4)&&!this.cfg.mute[t]&&this.cfg.vol[t]>0}
 answer(){
  const input=this.recorded
  this.recorded=[];this.pending=false
  this.send({input:''})
  if(input.length<2)return
  // Quantize the user's performance once. Never edit the stored master on playback.
  const unit=Math.max(this.unit,(input.at(-1).end-input[0].start)/30)
  const events=[]
  for(const [i,key] of input.entries()){
   const start=Math.round((key.start-input[0].start)/unit)
   const a=Math.min(32-input.length+i,Math.max(start,events.length?events.at(-1).a+1:0))
   if(events.length)events.at(-1).b=Math.min(a,events.at(-1).b)
   events.push({a,b:Math.min(32,a+Math.max(1,Math.round((key.end-key.start)/unit))),k:key.n})
  }
  this.theme=events
  this.age=0;this.passes=0;this.again=0
  this.reportTheme()
  this.replay('answer')
 }
 replay(kind){
  // Hand the user's existing take to a different available instrument.
  // Prefer leaving the backing lead alone where there is a choice.
  let t=-1
  for(let j=1;j<=4;j++){
   const candidate=(this.replyTo+j)%4
   if(!this.audible(candidate)||!River.melodic(this.cfg,candidate))continue
   if(t===-1)t=candidate
   if(candidate!==this.current.lead&&candidate!==this.replyTo){t=candidate;break}
  }
  if(t===-1)return
  this.off(t)
  const weight=Math.max(0,1-this.age/this.memorySpan())
  const take=kind==='return'?1:weight
  this.reply={track:t,start:this.grid,level:Math.round(55+38*take)}
  this.replyTo=t
  this.again=this.grid+this.theme.at(-1).b+Math.round(12+36*(1-weight))
  this.passes++
  this.send({answer:{track:t,kind}})
 }
 step(){
  // The accompaniment cursor wraps independently of the live take.
  const boundary=this.pos>=this.current.length
  if(boundary){
   for(let t=0;t<4;t++)if(t!==this.reply?.track&&!this.held[t]?.drone)this.off(t)
   this.pos=0;this.accented=false
   if(!this.fixed){
    if(this.score&&this.seq>=this.score.length){
     this.stopListening();for(let t=0;t<4;t++)this.off(t)
     this.running=false;this.mix()
     this.send({ended:true})
     return
    }
    this.next()
   }
  }
  const i=this.pos++
  for(let t=0;t<4;t++){
   const h=this.held[t]
   if(!h)continue
   if(h.drone){
    const e=this.current.events.find(x=>x.t===t&&x.role==='drone'&&x.a<=i&&i<x.b)
    if(!e||h.bow&&h.end<=this.grid||e.k!==h.note||!this.audible(t)||this.cfg.free&&t===this.cfg.live)this.off(t)
    else this.colour(t,'drone')
   }else if(h.end<=this.grid)this.off(t)
  }
  if(this.reply&&this.grid-this.reply.start>=this.theme.at(-1).b)this.cancelReply()
  if(this.pending&&!this.live&&this.time-this.lastKey>=this.unit*4)this.answer()
  const engaged=(this.fixed||!this.score||this.seq<this.score.length-1)&&!this.cfg.free&&this.theme
  if(engaged&&!this.pending&&!this.live&&!this.reply&&this.grid>=this.again){
   const returning=i===0&&!this.fixed&&this.current.phase===3&&this.seq%2===1
   if(returning||this.age<this.memorySpan()&&(i===0||!this.passes))
    this.replay(returning?'return':'recall')
  }
  for(const e of this.current.events){
   const t=e.t
   // Re-bow even on a repeated pitch. Only continuous tones tie across
   // phrase boundaries. A picked bass always waits for its next attack.
   const drone=e.role==='drone'&&!e.pluck
   if((drone?this.held[t]?.drone||i<e.a||i>=e.b:e.a!==i)||this.live?.t===t||!this.audible(t)||this.pending&&t===this.replyTo||
      this.reply?.track===t||this.cfg.free&&t===this.cfg.live)continue
   this.off(t)
   if(e.bow)this.s.gesture(t,3,e.contact)
   else if(drone||e.role==='reed'||e.pluck)this.colour(t,e.role)
   const g=this.focus
   if(g&&!this.accented&&g.t===t&&g.a===i){
    this.accented=true
    this.gesture={...g,start:this.grid,value:0}
   }
   // A human phrase takes the foreground. Suppress optional offbeats,
   // soften the answering line, and keep the pulse underneath it.
   const listening=this.reply||this.pending||this.live
   if(listening&&e.role==='link')continue
   const velocity=listening?(e.role ? .69 : .85):1
   this.perform(velocity===1?e:{...e,v:Math.round(e.v*velocity)},this.grid+e.b-i)
   if(drone){
    const h=this.held[t]
    h.drone=true
    if(e.breath||e.bow){h.breath=e.breath;h.bow=e.bow;h.start=this.grid}
    continue
   }
   // Independent release times leave just enough air for articulation.
   // Preserve the onset grid and let the instrument model ring after lift.
   const next=this.current.events.find(x=>x.t===t&&x.a===e.b)
   const wind=[2,18,20,22,25,26].includes(this.cfg.voices[t])
   const detach=next?.k===e.k?47:wind?(next?19:68):e.role==='link'?34:t===1?9:14
   this.held[t].lift=Math.min(this.unit*.31,detach*this.fs/1000)
  }
  const cursor=this.reply?this.grid-this.reply.start:-1
  if(this.reply){
   const t=this.reply.track
   for(const e of this.theme)if(e.a===cursor)
    this.perform({...e,t,v:this.reply.level},this.reply.start+e.b)
  }
  this.send({step:i,active:this.held.map(e=>e?.note||0),time:this.time/this.fs,cursor,
   remaining:this.theme?Math.max(0,1-this.age/this.memorySpan()):0})
  this.grid++
 }
 perform({t,k,v},end){
   if(this.held[t])this.off(t)
   if(this.gesture?.t===t&&this.gesture.shape==='soft'){
    v=Math.max(1,v-this.gesture.peak)
    this.send({soundingTechnique:true})
   }
   this.s.key(t,k,v)
   this.held[t]={note:k,end}
 }
 process(_,outs){
  if(!this.cfg)return true
  const [l,r]=outs[0]
  if(this.running){
   this.unit=this.fs*15/this.cfg.bpm
   if(this.tick<=0){
    this.step()
    this.span=this.unit*(this.current.pulse?.[this.pos-1]??1)
    this.tick+=this.span
   }
   for(let t=0;t<4;t++){
    const h=this.held[t]
    if(h?.breath)this.shapeXun(t,h)
    if(h?.bow)this.shapeBow(t,h)
    if(h&&!h.drone&&h.end===this.grid&&this.tick<=h.lift)this.off(t)
   }
   this.shapeGesture()
   this.tick-=128;this.time+=128
   if(this.theme&&!this.cfg.free)this.age+=128
  }
  this.s.render()
  for(let j=0;j<128;j++){l[j]=this.samples[j*2]/32768;r[j]=this.samples[j*2+1]/32768}
  return true
 }
}
registerProcessor('river',River)
