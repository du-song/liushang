// SPDX-License-Identifier: AGPL-3.0-only
// A separate SiZhu instance plays the reference. No key events enter memory.
let sample=null
function listenLabel(){
 const b=$('#listen')
 b.title=sample?L('停止试听','Stop preview'):L('试听完整母题','Play full theme')
 b.innerHTML=icon(sample?'stop':'play')
 b.setAttribute('aria-label',b.title)
 b.setAttribute('aria-pressed',String(!!sample))
}
function stopSample(resume=true){
 if(!sample)return
 const old=sample
 sample=null
 if(old.src){
  old.src.onended=null
  old.src.stop();old.src.disconnect()
 }
 cancelAnimationFrame(old.frame)
 all('#digits .audition').forEach(x=>x.classList.remove('audition'))
 if(resume&&old.resume){transport(true);send({type:'run',on:true})}
 listenLabel()
}
$('#listen').onclick=async()=>{
 if(sample)return stopSample()
 const job=sample={resume:false}
 listenLabel()
 try{
  await ready()
  if(sample!==job)return
  release()
  job.resume=playing
  if(playing){transport(false);send({type:'run',on:false})}
  const p=new River({processorOptions:opt})
  const z=cfg.voices[cfg.first],id=cfg.origin
  const notes=River.reading(id),meter=River.meter(id)
  const shift=River.quoteShift(notes,z),unit=15/cfg.bpm
  p.s.patch(0,z,0);p.s.volume(0,98);p.s.space(cfg.space,0,0)
  const total=meter.reduce((a,b)=>a+b)+(id===3?8:4)
  const frames=Math.ceil(total*unit*p.fs),buf=ctx.createBuffer(2,frames,p.fs)
  const l=buf.getChannelData(0),r=buf.getChannelData(1)
  let j=0,start=0,last=null
  for(let f=0;f<frames;f+=128){
   if(last!==null&&f>=(start-.18)*unit*p.fs){p.s.key(0,last,0);last=null}
   if(j<notes.length&&f>=start*unit*p.fs){
    last=River.fit(notes[j]+shift,z)
    p.s.key(0,last,93);start+=meter[j++]
   }
   p.s.render()
   for(let i=0;i<128&&f+i<frames;i++){
    const gain=Math.min(1,(frames-f-i)/2205)/32768
    l[f+i]=p.samples[i*2]*gain;r[f+i]=p.samples[i*2+1]*gain
   }
  }
  const src=job.src=ctx.createBufferSource()
  src.buffer=buf;src.connect(master)
  src.onended=()=>{if(job===sample)stopSample()}
  const when=ctx.currentTime
  src.start(when)
  function highlight(){
   if(job!==sample)return
   const pos=(ctx.currentTime-when)/unit
   all('#digits>*').forEach(x=>x.classList.toggle('audition',pos>=x.dataset.a&&pos<x.dataset.b))
   job.frame=requestAnimationFrame(highlight)
  }
  highlight()
 }catch{stopSample();notice(L('无法试听母题','Theme preview unavailable'))}
}

// Render in a worker so the instrument and playback controls remain responsive.
async function synthesize(River,opt,cfg,encoder,progress){
 const p=new River({processorOptions:opt})
 p.message({type:'init',cfg,run:true})
 const frames=Math.round(44100*15*p.current.story.total/cfg.bpm)+88200
 const output=[new Float32Array(128),new Float32Array(128)]
 const pcm=[new Int16Array(1152),new Int16Array(1152)]
 const chunks=[]
 if(!encoder){
  const header=new ArrayBuffer(44),d=new DataView(header)
  const put=(i,v)=>d.setUint32(i,v,true)
  for(const [i,s] of [[0,'RIFF'],[8,'WAVEfmt '],[36,'data']])for(let j=0;j<s.length;j++)d.setUint8(i+j,s.charCodeAt(j))
  put(4,36+frames*4);put(16,16);put(20,131073);put(24,44100);put(28,176400);put(32,1048580);put(40,frames*4)
  chunks.push(header)
 }
 let percent=-1
 for(let f=0;f<frames;f+=1152){
  const count=Math.min(1152,frames-f)
  for(let i=0;i<count;i+=128){
   p.process([],[output])
   for(let j=0;j<128&&i+j<count;j++){
    const gain=32767*Math.min(1,(frames-f-i-j)/22050)
    for(let k=0;k<2;k++)pcm[k][i+j]=gain*Math.tanh(output[k][j])
   }
  }
  if(encoder)chunks.push(encoder.encodeBuffer(pcm[0].subarray(0,count),pcm[1].subarray(0,count)))
  else{
   const block=new Int16Array(count*2)
   for(let i=0;i<count;i++){block[i*2]=pcm[0][i];block[i*2+1]=pcm[1][i]}
   chunks.push(block)
  }
  const n=Math.floor(100*f/frames)
  if(n!==percent){percent=n;await progress(n)}
 }
 if(encoder)chunks.push(encoder.flush())
 return new Blob(chunks,{type:encoder?'audio/mpeg':'audio/wav'})
}
const lameCode=LAMEHERE
function encodeMP3(c,progress){
 return new Promise((resolve,reject)=>{
  const body=['class AudioWorkletProcessor{constructor(){this.port={postMessage(){}}}};function registerProcessor(){}',processor,lameCode,
    synthesize.toString(),
    'onmessage=async({data})=>{try{const file=await synthesize(River,data.opt,data.cfg,new lamejs.Mp3Encoder(2,44100,192),p=>postMessage(p));postMessage(file)}catch(e){postMessage(null)}}'].join('\n')
  const url=URL.createObjectURL(new Blob([body],{type:'text/javascript'}))
  let w
  try{w=new Worker(url)}finally{URL.revokeObjectURL(url)}
  w.onerror=()=>{w.terminate();reject()}
  w.onmessage=({data})=>{
   if(typeof data==='number')return progress(data)
   w.terminate()
   if(data?.size)resolve(data)
   else reject()
  }
  try{w.postMessage({opt,cfg:c})}catch(e){w.terminate();reject(e)}
 })
}
$('#render').onclick=()=>{closeMenus();exportPiece(cfg)}
async function exportPiece(config){
 const b=$('#render'),more=$('#more')
 if(b.disabled)return notice(L('正在导出，请稍候','Export in progress'))
 const c=structuredClone(config)
 c.free=false
 const name=titleOf(c.origin)+'-'+seedText(c.seed)
 const progress=p=>{more.textContent=p+'%'}
 b.disabled=true
 try{
  let file
  try{file=await encodeMP3(c,progress)}
  catch{
   notice(L('MP3 编码不可用，改为下载 WAV','MP3 unavailable. Downloading WAV.'))
   file=await synthesize(River,opt,c,null,p=>{progress(p);return new Promise(ok=>setTimeout(ok,0))})
  }
  const a=document.createElement('a')
  a.href=URL.createObjectURL(file)
  a.download=name+(file.type==='audio/mpeg'?'.mp3':'.wav')
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),60000)
  notice(L('已生成 ','Rendered ')+a.download)
 }catch{notice('Could not render audio. Please try again.')}
 finally{more.innerHTML=icon('more');b.disabled=false}
}
