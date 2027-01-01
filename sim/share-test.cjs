// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Compare the actual QR consumer modules to the FM-1, without a DOM.
const assert=require('node:assert/strict'),fs=require('node:fs')
const firmware=new WebAssembly.Module(fs.readFileSync('.build/panel.wasm'))
const {synth,decodeToken}=Function(['audio','share'].map(name=>fs.readFileSync('sim/'+name+'.js','utf8')).join('\n')+';return {synth,decodeToken}')()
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
function open(token,draw=()=>{}){
 const {take,error}=decodeToken(token)
 if(error)throw Error(error[1])
 return synth(firmware,0,draw,0,null,take)
}
function storageExample(){
 const doc=fs.readFileSync('docs/storage.md','utf8')
 const bytes=name=>Buffer.from(doc.match(new RegExp('^'+name+'  (.+)$','m'))[1].replaceAll(' ',''),'hex')
 const slot=bytes('收藏'),wire=bytes('扫码')
 const link=doc.match(/https:\/\/sizhu\.org\/l\?1#([\w-]{32})/)
 assert.equal(slot.length,28)
 assert.deepEqual(Buffer.from(link[1],'base64url'),wire)
 assert.deepEqual(Buffer.from(decodeToken(link[1]).take),slot)
 const p=panel(1)
 new Uint8Array(p.memory.buffer,p.slot_data(),28).set(slot)
 assert(p.open_take())
 assert.deepEqual([2,4,5,6,7,12,33].map(p.status),[1,15576,60,1,3,1,0])
 assert.deepEqual([15,16,17,18,47,48,49,50].map(p.status),[70,39,34,27,1,2,3,4])
 tap(p,8);frame(p)
 assert.equal(url(p),link[0])
}
function main(){
 storageExample()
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
 for(const language of [0,0x40000000]){
  const saved=panel(55,0x1000534c|language)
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
 assert.equal(Buffer.from(url(c).split('#')[1],'base64url').readUInt32LE(4),75)
 tap(c,8);assert.equal(c.status(9),2);assert.equal(c.status(39),1)
 tap(c,13);tap(c,8);frame(c)
 assert.equal(Buffer.from(url(c).split('#')[1],'base64url').readUInt32LE(4),seed>>>0)
 assert.equal(c.status(4),seed);assert.equal(c.status(42),1)
 let good
 const count=c.title_count()
 for(let i=0;i<3*count;i++){
  const seed=i===0?0:i===3*count-1?0xffffffff:i*15793
  const p=panel(seed,c.start_mode(i%count,i/count|0,i%3,0))
  p.input(0,0,4);p.input(0,5,-3)
  if(i%2)tap(p,3)
  p.input(8,0,i%3)
  if(i%3)tap(p,1)
  tap(p,4);p.input(0,4,-7);tap(p,4);p.input(0,3,1);tap(p,5)
  if(i%2){
   const amb=p.status(12)
   tap(p,0)
   assert.equal(p.status(9),7);assert.equal(p.status(12),amb)
   for(let j=0;j<4;j++)p.input(0,3+j,(i+j)%3?-2:3)
   p.input(5,3,(i>>1)%8)
   // Wait for the live glides before comparing with the QR player's start.
   p.advance(44100)
   tap(p,5)
  }
  tap(p,7);tap(p,7);tap(p,8)
  const pixels=frame(p),link=url(p)
  assert.match(link,/^https:\/\/[^#]+#[A-Za-z0-9_-]{32}$/)
  assert.equal(link.length,p.status(2)<16?54:55)
  assert.equal(link.split('#')[0],'https://sizhu.org/l?'+p.status(2).toString(16))
  const token=link.split('#')[1]
  const full=Buffer.from(new Uint8Array(p.memory.buffer,p.slot_data(),28))
  assert.deepEqual(Buffer.from(decodeToken(token).take),full)
  assert.equal(full[21]>>6,i%3)
  assert(full.subarray(22).every(n=>!n))
  good=Buffer.from(full.subarray(0,22))
  assert.equal(good[0],2)
  assert.equal(token,protect(good))
  assert.equal(good.readUInt16LE(20)>>9&7,p.status(50))
  const peer=panel(515,0x534c|((i+1)%3)<<28)
  new Uint8Array(peer.memory.buffer,peer.slot_data(),28).set(full)
  assert(peer.open_take());assert.equal(peer.status(45),(i+1)%3)
  assert.equal(!!(good.readUInt16LE(20)&4095),!!(i%2))
  for(const k of [12,15,16,17,18,24,25,26,27,33,47,48,49,50])assert.equal(peer.status(k),p.status(k))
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
  let view
  const live=open(token,data=>view=data)
  live.frame()
  assert.equal(view.state[4]>>>0,seed)
  assert.equal(view.state[5],p.status(5))
  assert(view.names.some(name=>name.length))
  live.input([1,10,1]);live.input([1,10,0])
  tap(p,8);tap(p,10)
  for(let k=0;k<12;k++){
   const stereo=[new Float32Array(1024),new Float32Array(1024)]
   live.block(stereo)
   for(let j=0;j<8;j++){
    const samples=pcm(p)
    for(let n=0;n<256;n++)assert.equal(stereo[n&1][128*j+(n>>1)],Math.fround(samples[n]/32768*.66))
   }
  }
  const cursor=live.device.status(3)
  live.attachPanel(data=>view=data,Array.from(new Uint8Array(p.memory.buffer,p.slot_data(),p.slot_size())))
  live.frame()
  assert.equal(view.state[3],cursor)
  assert.equal(view.state[11],1)
  assert(!view.bookError&&!view.saved)
  assert.equal(view.state[4]>>>0,seed)
  live.input([1,8,1]);live.input([1,8,0]);live.frame()
  assert.equal(view.url,link)
  live.attachPanel(data=>view=data,[1,2,3])
  live.frame()
  assert(view.bookError&&!view.saved)
 }
 for(const [field,value] of [[0,0],[0,1],[0,128],[0,131],[0,3]]){
  const data=Buffer.from(good);data[field]=value
  const link=protect(data),{error}=decodeToken(link)
  assert.match(error[0],/不支持/)
  assert.match(error[1],/Unsupported/)
  const peer=panel(99)
  new Uint8Array(peer.memory.buffer,peer.slot_data(),22).set(data)
  assert.equal(peer.open_take(),0)
  const corrupt=link.slice(0,6)+(link[6]==='X'?'Y':'X')+link.slice(7)
  assert.throws(()=>open(corrupt),/damaged/)
 }
 for(const bad of ['', 'short',protect(good.slice(0,-1)),protect(good).slice(1)+'!',protect(good).replace(/^./,'_'),
                  protect(Buffer.from(good).fill(255,1,2)),protect(Buffer.from(good).fill(255,2,3))]){
  assert.throws(()=>open(bad),/damaged|Unsupported/)
 }
 console.log(3*count,'QR renders, PCM parity, live handoff, slot isolation and invalid links OK')
}
main()
