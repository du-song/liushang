// SPDX-License-Identifier: AGPL-3.0-only
// Capture the actual RGB565 framebuffer. The installer artwork stays on the host.
const fs=require('node:fs'), zlib=require('node:zlib')
const moduleData=new WebAssembly.Module(fs.readFileSync('.build/panel.wasm'))
function frame(id,clean){
 const p=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 p._initialize()
 p.boot(0x534f4e47)
 if(id)p.input(0,2,id)
 p.input(1,10,1)
 p.advance(44100*(clean?6:1))
 return new Uint16Array(p.memory.buffer,p.display(),240*240).slice()
}
const u32=n=>{const b=Buffer.alloc(4);b.writeUInt32BE(n);return b}
function chunk(name,bytes){
 const b=Buffer.concat([Buffer.from(name),bytes])
 return Buffer.concat([u32(bytes.length),b,u32(zlib.crc32(b))])
}
function png(frames,cell=240,height=240){
 const width=cell*frames.length
 const pixels=Buffer.alloc((width*3+1)*height)
 let i=0
 for(let y=0;y<height;y++){
  i++
  for(const f of frames)for(let x=0;x<cell;x++){
   const c=f[y*cell+x]
   pixels[i++]=(c>>11)*255/31
   pixels[i++]=(c>>5&63)*255/63
   pixels[i++]=(c&31)*255/31
  }
 }
 return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
  chunk('IHDR',Buffer.concat([u32(width),u32(height),Buffer.from([8,2,0,0,0])])),
  chunk('IDAT',zlib.deflateSync(pixels)),chunk('IEND',Buffer.alloc(0))])
}
fs.writeFileSync('.build/three.png',png([11,12,13].map(id=>frame(id,true))))
fs.writeFileSync('.build/river.png',png([frame(7,true)]))
fs.writeFileSync('.build/screens.png',png([frame(0,false),frame(1,true),frame(3,true),frame(10,true)]))

// Capture the two EDIT rows and the HOME guide from the same device state.
function controls(){
 const p=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 p._initialize()
 p.boot(0x534f4e47,0x4c530100|10|2<<4)
 const tap=id=>{p.input(1,id,1);p.input(1,id,0)}
 const read=()=>new Uint16Array(p.memory.buffer,p.display(),240*240).slice()
 tap(4);const volume=read()
 tap(4);const instrument=read()
 p.input(1,0,1);p.advance(30870);p.input(1,0,0);p.input(0,5,1)
 const space=read()
 tap(6);p.advance(44100);read()
 tap(6)
 return png([volume,instrument,space,read()])
}
fs.writeFileSync('.build/controls.png',controls())

function slots(){
 const p=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 p._initialize()
 p.boot(0x534f4e47,0x4c530147)
 const tap=id=>{p.input(1,id,1);p.input(1,id,0)}
 const read=()=>new Uint16Array(p.memory.buffer,p.display(),240*240).slice()
 tap(7);tap(7);p.input(0,2,1)
 tap(7);const empty=read()
 tap(12);const filled=read()
 tap(7);const confirm=read()
 p.input(1,7,1);p.advance(22050)
 return png([empty,filled,confirm,read()])
}
fs.writeFileSync('.build/slots.png',slots())

// Show the two distinct REC presses and the verified result.
for(const en of [false,true]){
 const p=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 p._initialize()
 p.boot(0x534f4e47,0x4c530147|(en?512:0))
 const tap=id=>{p.input(1,id,1);p.input(1,id,0)}
 const read=()=>new Uint16Array(p.memory.buffer,p.display(),240*240).slice()
 tap(7);tap(7);tap(7);tap(12)
 const slots=read()
 tap(11);const prompt=read()
 p.input(1,11,1);p.advance(44100)
 const progress=read()
 p.advance(46000);p.input(1,11,0)
 fs.writeFileSync('.build/reset'+(en?'-en':'')+'.png',png([slots,prompt,progress,read()]))
}

// Use the actual firmware artwork for the installer and the loader preview.
const full=frame(7,true)
const seal=Array.from({length:22*39},(_,i)=>full[(193+Math.floor(i/22))*240+8+i%22])
fs.writeFileSync('.build/seal.png',png([seal],22,39))
if(process.argv.includes('--update')){
 const raw=fs.readFileSync('.build/update.rgb565')
 const stages=Array.from({length:3},(_,i)=>new Uint16Array(raw.buffer,raw.byteOffset+i*115200,57600))
 for(const stage of stages)for(let i=0;i<seal.length;i++){
  if([0,21,836,857].includes(i))continue
  if(stage[(193+Math.floor(i/22))*240+8+i%22]!==seal[i])throw Error('Wrong seal on loader')
 }
 fs.writeFileSync('.build/update.png',png(stages))
}

// Capture four English screens using HOME on the live panel, not a mock-up.
function englishScreens(){
 const p=new WebAssembly.Instance(moduleData,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 p._initialize()
 p.boot(0x534f4e47,0x4c530168)
 const tap=id=>{p.input(1,id,1);p.input(1,id,0)}
 const read=()=>new Uint16Array(p.memory.buffer,p.display(),240*240).slice()
 p.input(1,6,1);p.advance(30870);p.input(1,6,0)
 const main=read()
 tap(4);tap(4);const mix=read()
 tap(7);tap(7);tap(7);tap(12);const book=read()
 tap(6);tap(6)
 return png([main,mix,book,read()])
}
fs.writeFileSync('.build/english.png',englishScreens())
