// SPDX-License-Identifier: AGPL-3.0-only
// The common envelope survives layout changes. Each entry owns its decoder,
// music engine, names and section boundaries. Never guess a newer renderer.
const $=id=>document.getElementById(id)
// The same FM-1 module dispatches both scores from the slot header.
const player={wasm:bytes,titles:TAKE_TITLES,english:TAKE_ENGLISH,parts:TAKE_PARTS,cut:TAKE_CUTS}
const editions=new Map([[1,{size:22,renderers:new Map([[1,player],[2,player]])}]])
const context=$('art').getContext('2d'),image=context.createImageData(240,240)
const panels=Array.from(document.querySelectorAll('.titles span')),bars=Array.from(document.querySelectorAll('#bars i'))
let moduleData,take,edition,info,ac,node,busy=false,playing=false,ended=false,session=0
let errorMessage=null,noticeMessage=['','']
const broken=['链接不完整或已损坏，请重新扫描流觞的二维码。','This link is incomplete or damaged. Scan the QR code again.']
function decodeToken(token){
 // Version 5-M fits 84 URL bytes, including the 20-byte HTTPS prefix.
 if(!/^[A-Za-z0-9_-]{7,64}$/.test(token)||token.length%4===1)return {error:broken}
 const base64=token.replace(/-/g,'+').replace(/_/g,'/')
 const raw=atob(base64)
 if(btoa(raw).replace(/=+$/,'')!==base64)return {error:broken}
 const d=Uint8Array.from(raw,x=>x.charCodeAt(0))
 const payload=d.subarray(0,-2)
 let crc=65535
 for(const b of payload){
  crc^=b<<8
  for(let j=0;j<8;j++)crc=((crc<<1)^(crc&32768?0x1021:0))&65535
 }
 if(crc!==(d[d.length-2]<<8|d[d.length-1]))return {error:broken}
 const layout=editions.get(payload[0])
 const version=payload[1]|payload[2]<<8
 if(layout&&payload.length!==layout.size)return {error:broken}
 const selected=layout?.renderers.get(version)
 if(!selected){
  const id='L'+payload[0]+' / R'+version
  return {error:['播放器暂不支持 '+id+'。请保留完整链接，稍后用兼容版本打开。',
   'This player does not support '+id+'. Keep the full link for a compatible player.']}
 }
 return {edition:selected,take:payload}
}
function setPlaying(value){
 playing=value
 $('play').setAttribute('aria-pressed',String(value))
 $('label').textContent=value?L('暂停','Pause'):ended?L('重播','Replay'):L('播放','Play')
}
function notify(message){
 noticeMessage=message
 $('notice').textContent=L(...message)
}
function translatePlayer(){
 document.title=L('流觞 · 扫码播放','Liushang · QR player')
 $('art').setAttribute('aria-label',L('流觞山水','Liushang landscape'))
 $('track').setAttribute('aria-label',L('演奏进度','Playback progress'))
 $('restart').title=L('从头播放','Play from the beginning')
 $('restart').setAttribute('aria-label',$('restart').title)
 setPlaying(playing)
 notify(noticeMessage)
 if(errorMessage)$('error').textContent=L(...errorMessage)
 if(!info)return
 const {state:s,parts}=info
 const title=L(edition.titles,edition.english)[s[2]]
 $('title').textContent=title
 document.title=title+' · '+L('流觞','Liushang')
 $('style').textContent=L(['弦歌','长吟','击节'],['Cantabile','Drone','Pulse'])[s[6]]
 const band=parts.map((name,i)=>L(name,edition.parts[name])+(s[14]>>i&1?L('（静音）',' (muted)'):''))
 $('instruments').textContent=band.join(' · ')
}
function paint({state:s,lcd,names:parts}){
 if(!info){
  const decoder=new TextDecoder()
  info={state:s,parts:parts.slice(0,s[7]).map(name=>decoder.decode(name))}
  $('seed').textContent=(s[4]>>>0).toString(36).toUpperCase().padStart(7,'0')
  $('tempo').textContent=s[5]+' BPM'
  translatePlayer()
  $('music').hidden=false
 }
 const {cut}=edition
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
function showError(labels){
 errorMessage=labels
 $('music').hidden=true;$('error').hidden=false;$('error').textContent=L(...labels)
}
function init(){
 bindLanguage(translatePlayer)
 if(!location.hash)return showError(['在流觞上按 ARP，扫描屏幕上的二维码，即可在这里听到那一版演绎。',
   'Press ARP on Liushang and scan the QR code on the display to listen to that take.'])
 const decoded=decodeToken(location.hash.slice(1))
 if(decoded.error)return showError(decoded.error)
 edition=decoded.edition
 take=decoded.take
 try{
  moduleData=new WebAssembly.Module(Uint8Array.from(atob(edition.wasm),x=>x.charCodeAt(0)))
  synth(moduleData,0,paint,0,null,take).frame()
 }catch(e){
  showError(e.message==='Unsupported take'?
   ['这份演绎的参数无效，请重新扫码。','This take has invalid settings. Scan its QR code again.']:
   ['浏览器无法载入播放器，请用新版 Safari 或 Chrome 打开。','The player could not load. Try the latest Safari or Chrome.'])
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
     worklet=false;discard();setPlaying(false);notify(['音频已中断，请再点一次播放。', 'Audio was interrupted. Press Play to try again.'])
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
 busy=true;notify(['', ''])
 try{
  if(restart||ended)discard()
  if(!restart&&playing&&ac?.state==='running'){await ac.suspend();setPlaying(false)}
  else await start()
 }catch{
  discard();setPlaying(false);notify(['无法启动音频，请在 Safari 或 Chrome 中重试。', 'Could not start audio. Try Safari or Chrome.'])
 }finally{busy=false}
}
$('play').onclick=()=>toggle()
$('restart').onclick=()=>toggle(true)
$('share').onclick=async()=>{
 const url=location.protocol==='file:'?'https://sizhu.org/l'+location.hash:location.href
 try{
  if(navigator.share){await navigator.share({title:document.title,url});return}
  await navigator.clipboard.writeText(url);notify(['已复制播放链接', 'Listening link copied'])
 }catch(e){if(e.name!=='AbortError')prompt(L('复制播放链接','Copy listening link'),url)}
}
addEventListener('hashchange',()=>location.reload())
addEventListener('pagehide',()=>{discard();setPlaying(false);if(ac){ac.close().catch(()=>{});ac=null;worklet=false}})
init()
