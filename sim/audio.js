// SPDX-License-Identifier: AGPL-3.0-only
// Identical render path in an AudioWorklet and in the fallback processor.
function synth(module,seed,send,mode=0,book=null,take=null){
 const s=new WebAssembly.Instance(module,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 s._initialize()
 if(s.boot(seed,mode)!==44100)throw Error('Unexpected sample rate')
 const slotBytes=()=>new Uint8Array(s.memory.buffer,s.slot_data(),s.slot_size())
 let bookError
 function restoreSlots(book){
  bookError=book!==null
  if(Array.isArray(book)&&book.every(x=>Number.isInteger(x)&&x>=0&&x<=255)){
   const bytes=slotBytes()
   if(book.length===180||book.length===260){
    const width=(book.length-4)/8
    bytes.fill(0)
    for(let i=0;i<8;i++){
     const slot=book.slice(i*width,(i+1)*width)
     if(slot.slice(28).some(Boolean))return
     bytes.set(slot.slice(0,28),i*28)
    }
    bytes.set(book.slice(-4),224)
   }else if(book.length===bytes.length)bytes.set(book)
   else return
   bookError=!s.slot_load()
  }
 }
 restoreSlots(book)
 if(take){
  if(take.length!==28)throw Error('Missing take')
  slotBytes().set(take)
  if(!s.open_take())throw Error('Unsupported take')
 }
 let revision=0,named=false
 let countdown=0,gain=.66,target=.66
 function frame(){
  const lcd=new Uint16Array(s.memory.buffer,take?s.painting():s.display(),57600).slice()
  const state=Array.from({length:29},(_,i)=>s.status(i))
  if(state[9]===7)for(let i=0;i<4;i++)state[15+i]=s.status(52+i)
  const bytes=new Uint8Array(s.memory.buffer)
  const names=(take&&!named)||state[9]===1||state[28]?Array.from({length:4},(_,i)=>{
   const ptr=s.part_name(i)
   return bytes.slice(ptr,bytes.indexOf(0,ptr))
  }):null
  if(take&&names)named=true
  let saved
  if(revision!==s.status(42)){
   revision=s.status(42)
   // A confirmed reset is the only user action that publishes an empty book.
   if(!state[11])bookError=false
   if(!bookError)saved=Array.from(slotBytes())
  }
  let url=''
  if(state[9]===6){
   const ptr=s.share_url()
   url=String.fromCharCode(...bytes.subarray(ptr,bytes.indexOf(0,ptr)))
  }
  send({lcd,state,names,saved,url,bookError,full:!!s.status(38)},[lcd.buffer])
 }
 function input([kind,id,value]){
  if(kind===3)target=value/100
  s.input(kind,id,value)
  countdown=0
 }
 function block([l,r]){
  for(let k=0;k<l.length;k+=128){
   const buffer=new Int32Array(s.memory.buffer,s.process_audio(),256)
   for(let i=0;i<128;i++){
    gain+=(target-gain)*.003
    l[k+i]=buffer[i*2]/32768*gain
    r[k+i]=buffer[i*2+1]/32768*gain
   }
   if((countdown-=128)<=0){frame();countdown=s.status(21)?2048:4096}
  }
 }
 // Switch the running take to the panel without rebuilding audio or importing
 // the sender's slot bank. Only a subsequent edit may publish a local save.
 function attachPanel(draw,slots){
  send=draw
  take=null
  restoreSlots(slots)
  revision=s.status(42)
  countdown=0
 }
 return {frame,input,block,device:s,attachPanel}
}
