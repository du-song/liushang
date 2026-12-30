// SPDX-License-Identifier: AGPL-3.0-only
// Shared takes use the firmware renderer. Never touch the simulator's local slots.
const $=id=>document.getElementById(id)
const names=TAKE_TITLES,cut=TAKE_CUTS
const context=$('art').getContext('2d'),image=context.createImageData(240,240)
const panels=Array.from(document.querySelectorAll('.titles span')),bars=Array.from(document.querySelectorAll('#bars i'))
let moduleData,take,ac,node,busy=false,playing=false,ended=false,first=true,session=0
function decodeToken(token){
 if(!/^[A-Za-z0-9_-]{32}$/.test(token))return null
 const d=Uint8Array.from(atob(token.replace(/-/g,'+').replace(/_/g,'/')),x=>x.charCodeAt(0))
 let crc=65535
 for(const b of d.subarray(0,22)){
  crc^=b<<8
  for(let j=0;j<8;j++)crc=((crc<<1)^(crc&32768?0x1021:0))&65535
 }
 if(crc!==(d[22]<<8|d[23]))return null
 return d.slice(0,22)
}
function setPlaying(value){
 playing=value
 $('play').setAttribute('aria-pressed',String(value))
 $('label').textContent=value?'暂停':ended?'重播':'播放'
}
function paint({state:s,lcd,names:parts}){
 if(first){
  first=false
  $('title').textContent=names[s[2]]
  document.title=names[s[2]]+' · 流觞'
  $('seed').textContent=(s[4]>>>0).toString(36).toUpperCase().padStart(7,'0')
  $('style').textContent=['弦歌','长吟','击节'][s[6]]
  $('tempo').textContent=s[5]+' BPM'
  const decoder=new TextDecoder()
  const band=parts.slice(0,s[7]).map((name,i)=>decoder.decode(name)+(s[14]>>i&1?'（静音）':''))
  $('instruments').textContent=band.join(' · ')
  $('music').hidden=false
 }
 for(let i=0;i<lcd.length;i++){
  const c=lcd[i],j=i*4
  image.data[j]=(c>>11)*255/31;image.data[j+1]=(c>>5&63)*255/63
  image.data[j+2]=(c&31)*255/31;image.data[j+3]=255
 }
 context.putImageData(image,0,0)
 const n=s[13]?30:s[3]+s[8]/Math.max(1,s[19])
 $('track').setAttribute('aria-valuenow',String(Math.floor(n*100/30)))
 for(let i=0;i<5;i++){
  panels[i].classList.toggle('here',n>=cut[i]&&n<cut[i+1])
  bars[i].style.setProperty('--at',Math.max(0,Math.min(1,(n-cut[i])/(cut[i+1]-cut[i])))*100+'%')
 }
 if(s[13]&&!ended){
  ended=true;setPlaying(false)
  const last=session
  setTimeout(()=>{if(last===session&&ended&&ac)ac.suspend().catch(()=>{})},3000)
 }
}
function showError(text){
 $('music').hidden=true;$('error').hidden=false;$('error').textContent=text
}
function init(){
 if(!location.hash)return showError('在流觞上按 ARP，扫描屏幕上的二维码，即可在这里听到那一版演绎。')
 take=decodeToken(location.hash.slice(1))
 if(!take)return showError('链接不完整或已损坏，请重新扫描流觞的二维码。')
 if(take[0]!==1||take[1]!==1||take[2]!==0)return showError('此链接需要其他版本的流觞播放器。请保留完整链接。')
 try{
  moduleData=new WebAssembly.Module(Uint8Array.from(atob(bytes),x=>x.charCodeAt(0)))
  synth(moduleData,0,paint,0,null,take).frame()
 }catch(e){
  showError(e.message==='Unsupported take'?'这份演绎的参数无效，请重新扫码。':'浏览器无法载入播放器，请用新版 Safari 或 Chrome 打开。')
 }
}
function discard(){
 session++
 if(!node)return
 node.disconnect()
 if(node.port){node.port.onmessage=null;node.port.close()}
 else node.onaudioprocess=null
 node=null
}
let worklet=false
async function start(){
 if(!ac){
  ac=new AudioContext({sampleRate:44100,latencyHint:'interactive'})
  await ac.resume()
  if(ac.audioWorklet){
   const url=URL.createObjectURL(new Blob([$('audio').textContent],{type:'text/javascript'}))
   try{await ac.audioWorklet.addModule(url);worklet=true}catch{}finally{URL.revokeObjectURL(url)}
  }
 }else await ac.resume()
 if(ac.sampleRate!==44100)throw Error('44.1 kHz')
 if(!node){
  const current=++session,receive=data=>{if(current===session)paint(data)}
  if(worklet){
   try{
    node=new AudioWorkletNode(ac,'fm1',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],processorOptions:{module:moduleData,seed:0,take}})
    node.port.onmessage=e=>receive(e.data)
    node.port.postMessage([1,10,1]);node.port.postMessage([1,10,0])
    node.onprocessorerror=()=>{
     if(current!==session)return
     worklet=false;discard();setPlaying(false);$('notice').textContent='音频已中断，请再点一次播放。'
    }
   }catch{worklet=false;node=null}
  }
  if(!node){
   const sound=synth(moduleData,0,receive,0,null,take)
   node=ac.createScriptProcessor(1024,0,2)
   node.onaudioprocess=e=>sound.block([e.outputBuffer.getChannelData(0),e.outputBuffer.getChannelData(1)])
   sound.input([1,10,1]);sound.input([1,10,0])
  }
  ended=false
  node.connect(ac.destination)
 }
 setPlaying(true)
}
async function toggle(restart=false){
 if(busy||$('music').hidden)return
 busy=true;$('notice').textContent=''
 try{
  if(restart||ended)discard()
  if(!restart&&playing&&ac?.state==='running'){await ac.suspend();setPlaying(false)}
  else await start()
 }catch{
  discard();setPlaying(false);$('notice').textContent='无法启动音频，请在 Safari 或 Chrome 中重试。'
 }finally{busy=false}
}
$('play').onclick=()=>toggle()
$('restart').onclick=()=>toggle(true)
$('share').onclick=async()=>{
 const url=location.protocol==='file:'?'https://sizhu.org/l'+location.hash:location.href
 try{
  if(navigator.share){await navigator.share({title:document.title,url});return}
  await navigator.clipboard.writeText(url);$('notice').textContent='已复制播放链接'
 }catch(e){if(e.name!=='AbortError')prompt('复制播放链接',url)}
}
addEventListener('hashchange',()=>location.reload())
addEventListener('pagehide',()=>{discard();setPlaying(false);if(ac){ac.close().catch(()=>{});ac=null;worklet=false}})
init()
