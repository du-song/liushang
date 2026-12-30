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
function listener(hash){
 const el=()=>({hidden:true,textContent:'',classList:{toggle(){}},style:{setProperty(){}},setAttribute(){}})
 const controls=Object.fromEntries(['music','error','title','style','seed','tempo','art','play','restart','share','track','label','instruments','notice','audio'].map(k=>[k,el()]))
 controls.audio.textContent=audio
 controls.art.getContext=()=>({createImageData:()=>({data:new Uint8ClampedArray(240*240*4)}),putImageData(){}})
 const document={getElementById:k=>controls[k],querySelectorAll:()=>Array.from({length:5},el)}
 let sink
 class AudioContext{
  sampleRate=44100
  resume(){this.state='running'}
  suspend(){this.state='suspended'}
  createScriptProcessor(){return sink={connect(){},disconnect(){}}}
 }
 const ctx=vm.createContext({atob,TextDecoder,WebAssembly,document,location:{hash},AudioContext,addEventListener(){},setTimeout(){}})
 vm.runInContext(audio+'\n'+js,ctx)
 return {controls,render(){
  const l=new Float32Array(1024),r=new Float32Array(1024)
  sink.onaudioprocess({outputBuffer:{getChannelData:i=>i?r:l}})
  return [l,r]
 }}
}
async function main(){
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
 for(let i=0;i<42;i++){
  const seed=i===0?0:i===41?0xffffffff:i*15793
  const p=panel(seed,0x4c530100|i%14|(i/14|0)<<4|(i%2)<<6)
  p.input(0,0,4);p.input(0,5,-3)
  if(i%2)tap(p,0)
  if(i%3)tap(p,1)
  tap(p,4);p.input(0,4,-7);tap(p,4);p.input(0,3,1);tap(p,5)
  tap(p,7);tap(p,7);tap(p,8)
  const pixels=frame(p),link=url(p)
  assert.match(link,/^https:\/\/[^#]+#[A-Za-z0-9_-]{32}$/)
  assert(link.length<=84)
  const token=link.split('#')[1]
  good=Buffer.from(new Uint8Array(p.memory.buffer,p.slot_data(),22))
  assert.equal(token,protect(good))
  for(let j=0;j<240*240;j++){
   const x=j%240,y=j/240|0
   if(x<27||y<27||x>=212||y>=212)assert.equal(pixels[j],65535)
   else assert.equal(pixels[j],pixels[j-(y-27)%5*240-(x-27)%5])
  }
  const {controls,render}=listener('#'+token)
  assert(!controls.music.hidden&&controls.error.hidden)
  assert.equal(controls.seed.textContent,seed.toString(36).toUpperCase().padStart(7,'0'))
  assert.equal(controls.tempo.textContent,p.status(5)+' BPM')
  assert(controls.instruments.textContent.length)
  await controls.play.onclick();assert.equal(controls.label.textContent,'暂停')
  tap(p,8);tap(p,10)
  for(let k=0;k<12;k++){
   const stereo=render()
   for(let j=0;j<8;j++){
    const samples=pcm(p)
    for(let n=0;n<256;n++)assert.equal(stereo[n&1][128*j+(n>>1)],Math.fround(samples[n]/32768*.66))
   }
  }
  await controls.play.onclick();assert.equal(controls.label.textContent,'播放')
  await controls.restart.onclick();assert.equal(controls.label.textContent,'暂停')
 }
 for(const bad of ['', '#short','#'+protect(good).slice(1)+'!', '#'+protect(good).replace(/^./,'_'),
                  '#'+protect(Buffer.from(good).fill(255,1,2)), '#'+protect(Buffer.from(good).fill(255,7,8))]){
  const {controls}=listener(bad)
  assert(controls.music.hidden&&!controls.error.hidden&&controls.error.textContent)
 }
 console.log('ARP and saved slots, no audio interruption, stable through roam, 42 browser renders, CRC and invalid links OK')
}
main().catch(e=>{console.error(e);process.exitCode=1})
