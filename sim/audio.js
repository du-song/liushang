// SPDX-License-Identifier: AGPL-3.0-only
// Identical render path in an AudioWorklet and in the fallback processor.
function synth(module,seed,send,mode=0){
 const s=new WebAssembly.Instance(module,{wasi_snapshot_preview1:{random_get:()=>0}}).exports
 s._initialize()
 if(s.boot(seed,mode)!==44100)throw Error('Unexpected sample rate')
 let countdown=0,gain=.66,target=.66
 function frame(){
  const lcd=new Uint16Array(s.memory.buffer,s.display(),57600).slice()
  const state=Array.from({length:29},(_,i)=>s.status(i))
  const bytes=new Uint8Array(s.memory.buffer)
  const names=state[9]===1||state[28]?Array.from({length:4},(_,i)=>{
   const ptr=s.part_name(i)
   return bytes.slice(ptr,bytes.indexOf(0,ptr))
  }):null
  send({lcd,state,names,full:!!s.status(38)},[lcd.buffer])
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
 return {frame,input,block}
}
if(typeof AudioWorkletProcessor!=='undefined'){
 class Panel extends AudioWorkletProcessor{
  constructor(opt){
   super()
   const {module,seed,mode}=opt.processorOptions
   this.core=synth(module,seed,(data,transfer)=>this.port.postMessage(data,transfer),mode)
   this.port.onmessage=e=>this.core.input(e.data)
  }
  process(_,outputs){this.core.block(outputs[0]);return true}
 }
 registerProcessor('fm1',Panel)
}
