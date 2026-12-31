// SPDX-License-Identifier: AGPL-3.0-only
// Verify the frame shown by ARP, then run the *bundled* mobile player with
// an in-memory audio sink. No network, browser storage or FM-1 is required.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm')
const firmware=new WebAssembly.Module(fs.readFileSync('.build/panel.wasm'))
const page=fs.readFileSync('.build/l.html','utf8')
const [audio,js]=[...page.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map(m=>m[1])
const panel=(seed,mode=0)=>{
 const p=new WebAssembly.Instance(firmware,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 p._initialize();p.boot(seed,mode);return p
}
const tap=(p,n)=>{p.input(1,n,1);p.input(1,n,0)}
const frame=p=>new Uint16Array(p.memory.buffer,p.display(),57600).slice()
function url(p){
 const u=p.share_url(),memory=Buffer.from(p.memory.buffer)
 return memory.toString('ascii',u,memory.indexOf(0,u))
}
function protect(data){
 let crc=0xffff
 for(const x of data){
  crc^=x<<8
  for(let i=0;i<8;i++)crc=((crc&0x8000?0x1021:0)^(crc<<1))&65535
 }
 return Buffer.concat([data,Buffer.from([crc>>8,crc&255])]).toString('base64url')
}
function listener(hash,languages=['zh-CN'],storage){
 const labels=[...page.matchAll(/data-en="([^"]*)">([^<]+)</g)].map(m=>({dataset:{en:m[1]},textContent:m[2]}))
 const el=()=>({hidden:true,textContent:'',classList:{toggle(){}},style:{setProperty(){}},setAttribute(){}})
 const controls=Object.fromEntries(['lang','music','error','title','style','seed','tempo','art','play','restart','share','track','label','instruments','notice','audio'].map(k=>[k,el()]))
 controls.audio.textContent=audio
 controls.art.getContext=()=>({createImageData:()=>({data:new Uint8ClampedArray(240*240*4)}),putImageData(){}})
 const document={documentElement:{},getElementById:k=>controls[k],querySelectorAll:sel=>sel==='[data-en]'?labels:Array.from({length:5},el)}
 let sink
 class AudioContext{
  sampleRate=44100
  resume(){this.state='running'}
  suspend(){this.state='suspended'}
  createScriptProcessor(){return sink={connect(){},disconnect(){}}}
 }
 const navigator={languages},events={}
 const ctx=vm.createContext({atob,btoa,TextDecoder,WebAssembly,document,location:{hash},AudioContext,
   window:{addEventListener:(name,action)=>events[name]=action},navigator,localStorage:storage,addEventListener(){},setTimeout(){}})
 vm.runInContext(audio+'\n'+js,ctx)
 return {controls,labels,document,navigator,events,render(){
  const l=new Float32Array(1024),r=new Float32Array(1024)
  sink.onaudioprocess({outputBuffer:{getChannelData:i=>i?r:l}})
  return [l,r]
 }}
}
async function main(){
 const primary=panel(0,0x4c530100)
 tap(primary,8);frame(primary)
 const testHash='#'+url(primary).split('#')[1]
 const pref={value:null,getItem(){return this.value},setItem(k,v){this.value=v},removeItem(){this.value=null}}
 const auto=listener(testHash,['ja','en-CA','zh'],pref)
 assert.equal(auto.document.documentElement.lang,'en')
 assert.equal(auto.controls.title.textContent,'Drifting Cups')
 assert(auto.labels.some(el=>el.textContent==='Variation'))
 auto.controls.lang.onclick()
 assert.equal(auto.controls.title.textContent,'曲水流觞')
 assert.equal(pref.value,'zh')
 assert.equal(listener(testHash,['en'],pref).document.documentElement.lang,'zh-Hans')
 auto.controls.lang.onclick();assert.equal(pref.value,null)
 auto.navigator.languages=['zh-Hant-TW'];auto.events.languagechange()
 assert.equal(auto.controls.title.textContent,'曲水流觞')
 assert.equal(listener(testHash,['de']).document.documentElement.lang,'en')
 assert.equal(listener(testHash,['zh-HK']).document.documentElement.lang,'zh-Hans')
 const blank=listener('', ['en']).controls
 assert.match(blank.error.textContent,/Press ARP/)
 blank.lang.onclick();assert.match(blank.error.textContent,/二维码/)
 console.log('Current link and language preferences OK')
 const a=panel(42),b=panel(42)
 tap(a,10);tap(b,10);tap(a,8)
 const before=frame(a),frozen=url(a)
 assert.equal(a.status(9),6);assert(a.status(0)&256)
 const pcm=p=>new Int32Array(p.memory.buffer,p.process_audio(),256)
 for(let i=0;i<3300;i++){
  assert.deepEqual(pcm(a),pcm(b))
  if(!(i%150))assert.deepEqual(frame(a),before)
 }
 assert(a.status(3)>0)
 for(let i=0;i<5000&&a.status(4)===42;i++)a.advance(4410)
 assert.notEqual(a.status(4),42);assert.deepEqual(frame(a),before);assert.equal(url(a),frozen)
 tap(a,8);assert.equal(a.status(9),0);assert.equal(url(a),'')
 tap(a,8);frame(a);assert.notEqual(url(a),frozen)
 tap(a,6);assert.equal(a.status(9),4)
 tap(a,8);tap(a,8);assert.equal(a.status(9),4)
 // An occupied slot must show its own title, landscape and code. Exiting
 // restores the current theme, even if it changed after the save.
 for(const language of [0,512]){
  const saved=panel(55,0x4c530140|language)
  tap(saved,8);const expected=frame(saved);tap(saved,8)
  tap(saved,7);tap(saved,7);saved.input(0,2,1)
  const now=frame(saved)
  tap(saved,7);tap(saved,12);tap(saved,8)
  assert.deepEqual(frame(saved),expected)
  tap(saved,8);tap(saved,5);assert.deepEqual(frame(saved),now)
 }
 const c=panel(75)
 tap(c,7);tap(c,7);tap(c,11);const seed=c.status(4)
 tap(c,7);tap(c,12);assert.equal(c.status(39),1)
 tap(c,8);frame(c)
 assert.equal(Buffer.from(url(c).split('#')[1],'base64url').readUInt32LE(3),75)
 tap(c,8);assert.equal(c.status(9),2);assert.equal(c.status(39),1)
 tap(c,13);tap(c,8);frame(c)
 assert.equal(Buffer.from(url(c).split('#')[1],'base64url').readUInt32LE(3),seed>>>0)
 assert.equal(c.status(4),seed);assert.equal(c.status(42),1)
 let good
 for(let i=0;i<48;i++){
  const seed=i===0?0:i===47?0xffffffff:i*15793
  const p=panel(seed,0x4c530100|i%16|(i/16|0)<<4|(i%3)<<6)
  p.input(0,0,4);p.input(0,5,-3)
  if(i%2)tap(p,0)
  if(i%3)tap(p,1)
  tap(p,4);p.input(0,4,-7);tap(p,4);p.input(0,3,1);tap(p,5)
  if(i%2){
   const amb=p.status(12)
   p.input(1,0,1);p.advance(30870);p.input(1,0,0)
   assert.equal(p.status(9),7);assert.equal(p.status(12),amb)
   for(let j=0;j<4;j++)p.input(0,3+j,(i+j)%3?-2:3)
   // Wait for the live glides before comparing with the QR player's start.
   p.advance(44100)
   tap(p,5)
  }
  tap(p,7);tap(p,7);tap(p,8)
  const pixels=frame(p),link=url(p)
  assert.match(link,/^https:\/\/[^#]+#[A-Za-z0-9_-]{32}$/)
  assert(link.length<=60)
  assert.equal(link.split('#')[0],'https://sizhu.org/l?t='+String(p.status(2)).padStart(2,'0'))
  const token=link.split('#')[1]
  good=Buffer.from(new Uint8Array(p.memory.buffer,p.slot_data(),22))
  assert.equal(good.readUInt16LE(1),2)
  assert.equal(token,protect(good))
  assert.equal(good[0],1);assert.equal(good[9]&128,0)
  const peer=panel(515,0x4c530100|((i+1)%3)<<6)
  new Uint8Array(peer.memory.buffer,peer.slot_data(),22).set(good)
  assert(peer.open_take());assert.equal(peer.status(45),(i+1)%3)
  assert.equal(!!(good[9]&4),!!(i%2))
  for(const k of [15,16,17,18,24,25,26,27,47,48,49,50])assert.equal(peer.status(k),p.status(k))
  for(let j=0;j<3;j++){
   tap(peer,9);tap(peer,8);frame(peer)
   assert.equal(url(peer),link)
   tap(peer,8)
  }
  // The 37 x 37 matrix and the 4-module quiet zone must be free of artwork.
  for(let y=30;y<210;y++)for(let x=30;x<210;x++){
   const j=y*240+x
   if(x<46||y<46||x>=194||y>=194)assert.equal(pixels[j],0xffdc)
   else{
    assert(pixels[j]===0xffdc||pixels[j]===0x0925)
    assert.equal(pixels[j],pixels[j-(y-46)%4*240-(x-46)%4])
   }
  }
  const {controls,render}=listener('#'+token)
  assert(!controls.music.hidden&&controls.error.hidden)
  assert.equal(controls.seed.textContent,seed.toString(36).toUpperCase().padStart(7,'0'))
  assert.equal(controls.tempo.textContent,p.status(5)+' BPM')
  assert(controls.instruments.textContent.length)
  await controls.play.onclick();assert.equal(controls.label.textContent,'暂停')
  controls.lang.onclick()
  assert.equal(controls.label.textContent,'Pause')
  assert.match(controls.instruments.textContent,/^[A-Za-z0-9 ()·.]+$/)
  assert(!controls.instruments.textContent.includes('undefined'))
  assert.match(controls.title.textContent,/^[A-Za-z &]+$/)
  assert.equal(controls.seed.textContent,seed.toString(36).toUpperCase().padStart(7,'0'))
  tap(p,8);tap(p,10)
  for(let k=0;k<12;k++){
   const stereo=render()
   for(let j=0;j<8;j++){
    const samples=pcm(p)
    for(let n=0;n<256;n++)assert.equal(stereo[n&1][128*j+(n>>1)],Math.fround(samples[n]/32768*.66))
   }
  }
  controls.lang.onclick()
  await controls.play.onclick();assert.equal(controls.label.textContent,'播放')
  await controls.restart.onclick();assert.equal(controls.label.textContent,'暂停')
 }
 for(const [field,value] of [[0,2],[1,1],[1,3],[2,1]]){
  const data=Buffer.from(good);data[field]=value
  const link='#'+protect(data),{controls}=listener(link,['en'])
  assert(controls.music.hidden&&controls.error.textContent.includes('Unsupported'))
  controls.lang.onclick()
  assert(controls.error.textContent.includes('不支持'))
  const peer=panel(99)
  new Uint8Array(peer.memory.buffer,peer.slot_data(),22).set(data)
  assert.equal(peer.open_take(),0)
  const corrupt=link.slice(0,6)+(link[6]==='X'?'Y':'X')+link.slice(7)
  assert.match(listener(corrupt,['en']).controls.error.textContent,/damaged/)
 }
 assert.match(listener('#'+protect(good.slice(0,-1)),['en']).controls.error.textContent,/damaged/)
 for(const bad of ['', '#short','#'+protect(good).slice(1)+'!', '#'+protect(good).replace(/^./,'_'),
                  '#'+protect(Buffer.from(good).fill(255,1,2)), '#'+protect(Buffer.from(good).fill(255,7,8))]){
  const {controls}=listener(bad)
  assert(controls.music.hidden&&!controls.error.hidden&&controls.error.textContent)
 }
 console.log('ARP and saved slots, no audio interruption, stable through roam, 48 browser renders, CRC and invalid links OK')
}
main().catch(e=>{console.error(e);process.exitCode=1})
