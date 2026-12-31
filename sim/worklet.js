// SPDX-License-Identifier: AGPL-3.0-only
if(typeof AudioWorkletProcessor!=='undefined'){
 class Panel extends AudioWorkletProcessor{
  constructor(opt){
   super()
   const {module,seed,mode,book,take}=opt.processorOptions
   this.core=synth(module,seed,(data,transfer)=>this.port.postMessage(data,transfer),mode,book,take)
   this.port.onmessage=e=>this.core.input(e.data)
  }
  process(_,outputs){this.core.block(outputs[0]);return true}
 }
 registerProcessor('fm1',Panel)
}
