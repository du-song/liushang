// SPDX-License-Identifier: AGPL-3.0-only
const $=sel=>document.querySelector(sel),$$=sel=>[...document.querySelectorAll(sel)]
const canvas=$('canvas'),ctx=canvas.getContext('2d'),screenPixels=ctx.createImageData(240,240)
const moduleData=new WebAssembly.Module(Uint8Array.from(atob(bytes),x=>x.charCodeAt(0)))
const resumeKey='liushang.fm1.start.v1'
let seed=crypto.getRandomValues(new Uint32Array(1))[0],mode=0,lastStart=''
try{
 const saved=JSON.parse(localStorage.getItem(resumeKey))
 if(Array.isArray(saved)&&saved.length===2&&saved.every(n=>Number.isInteger(n)&&n===(n>>>0))&&
    (saved[0]&0xfffffd00)===0x4c530100&&(saved[0]>>6&3)<3&&(saved[0]>>4&3)<3){
  mode=saved[0]; seed=saved[1]
 }
}catch{}
// Keep the original collection for rollback. Only a successful user save writes v2.
const bookKey='liushang.fm1.book.v2'
let book=null,bookLocked=false
try{
 const current=localStorage.getItem(bookKey)
 const raw=current??localStorage.getItem('liushang.fm1.book.v1')
 if(raw!==null){
  book=JSON.parse(raw)
  if(!Array.isArray(book))bookLocked=true
 }
}catch{bookLocked=true}
const turns=[['SELECT','速度','转动调整每分钟拍数'],['ALGORITHM','织体','切换弦歌、长吟、击节'],['PRESETS','选曲','转动换曲 · 演奏中等到下句切换'],['K1','守意','保留母题的程度'],['K2','疏密','伴奏的疏密'],['K3','变化','展开时旋律的变化幅度'],['K4','技法','长音上的点染 · 归零关闭'],['MASTER','音量','总音量']]
const actions=[
 ['FX','环境','短按切换环境声，长按调空间'],['SCL','应答','开启后弹两音，停一拍听回应'],['ENV','声部','轮换一至四声部'],
 ['LFO','留白','按住只留主奏，松开恢复'],['EDIT','配器','按一次调音量，再按换乐器 · 1'],['GLO','编曲','回到编曲，调守意、疏密、变化、技法 · 2'],
 ['HOME','','回全画，再按查看速查，长按切换中英文 · Esc'],['SAVE','存取','OCT 选位，再按存入，长按读取 · 3'],['ARP','分享','显示二维码 · 再按返回 · 4'],
 ['SEQ','播放方式','切换主题漫游、下一主题和单曲循环'],['PLAY','播放','播放或暂停 · 空格'],['REC','再演绎','短按再演绎，长按回到上一版 · 5'],
 ['OCT −','','降低八度'],['OCT +','','升高八度']]
const titles=['曲水流觞','梅花三弄','渔樵问答','平沙落雁','良宵引','箕山秋月','秋塞吟','流水','酒狂','潇湘水云','广陵散','普庵咒','阳关三叠','阳春白雪','夕阳箫鼓','神人畅']
const white=[0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26],black=[1,3,5,8,10,13,15,17,20,22,25]
const blacks=['引子','呈示','变奏','高潮','回归','一','二','三','四','合','拂弦']
const keys='ASDFGHJKLZXCVBNM',darkKeys='QWERTYUIOP['
const controls={'1':4,'2':5,'3':7,'4':8,'5':11,' ':10,Escape:6,Shift:3}
function keyboardKey(e){
 const c=e.code||''
 if(/^Key[A-Z]$/.test(c))return c.slice(3)
 if(/^Digit[1-5]$/.test(c))return c.slice(5)
 if(c==='BracketLeft')return '['
 return e.key.length===1?e.key.toUpperCase():e.key
}
let sound=null,ac,contextStarted,send=null,pending=[],state=[],master=66,hover='',failure=''
const decodeName=new TextDecoder()
const titlesEn=TAKE_TITLES_EN
const turnsEn=[
 ['Tempo','Beats per minute'],['Style','Cantabile, Drone or Pulse'],['Piece','Select a piece for the next phrase'],
 ['Fidelity','How closely the melody follows its theme'],['Density','How often the other parts join in'],
 ['Variation','How far the melody develops'],['Ornament','Set to zero for plain notes'],['Volume','Master volume']]
const actionsEn=[
 ['Ambience','Tap for ambience, hold for space'],['Reply','Play two notes and pause for a beat'],['Parts','Cycle through one to four parts'],
 ['Solo','Hold to hear the lead alone'],['Mix','Tap for volume, tap again for instruments · 1'],['Arrange','Return to arrangement controls · 2'],
 ['','Show artwork or quick guide. Hold to switch language · Esc'],['Slots','Choose with OCT, tap to save, hold to load · 3'],['Share','Show or hide the QR code · 4'],
 ['Mode','Cycle through Roam, Next theme and Repeat'],['Play','Play or pause · Space'],['New take','Tap for a new take, hold for the previous one · 5'],
 ['','Octave down'],['','Octave up']]
const blacksEn=['Intro','Theme','Var.','Climax','Return','1','2','3','4','All','Strum']
let english
function localize(en){
 if(english===en)return
 english=en
 hover=''
 $('html').lang=en?'en':'zh-Hans'
 $('.sub').textContent=en?'FM-1   /   Panel simulator':'FM-1   /   面板模拟器'
 $('#welcome').textContent=en?'Opening strum':'开机拂弦'
 $('#manual span').textContent=en?'Guide':'演奏指南'
 $('#how').textContent=en?'Start with Drifting Cups':'从《曲水流觞》开始'
 $('#guideZh').hidden=en
 $('#guideEn').hidden=!en
 $('#share').textContent=en?'Open player':'打开播放页'
 $('dialog button').setAttribute('aria-label',en?'Close':'关闭')
 canvas.setAttribute('aria-label',en?'Liushang display':'流觞屏幕')
 const tips=en?['1 Mix   2 Arrange','A S D F Play along','Hold Esc for 中文']:['1 配器　2 编曲','A S D F 跟弹','长按 Esc · English']
 $$('.tips span').forEach((el,i)=>el.textContent=tips[i])
 for(const [prefix,zh,other] of [['e',turns,turnsEn],['b',actions,actionsEn]]){
  zh.forEach(([key,caption,tip],i)=>{
   const el=$('#'+prefix+i)
   el.querySelector('small').textContent=en?other[i][0]:caption
   el.setAttribute('aria-label',key+' · '+(en?other[i][1]:tip))
  })
 }
 for(let i=0;i<27;i++){
  const el=$('#p'+i),k=black.indexOf(i)
  if(k>=0)el.querySelector('span').textContent=en?blacksEn[k]:blacks[k]
  el.setAttribute('aria-label',en?(
   k<0?'White key '+(white.indexOf(i)+1)+' · Play two notes and pause for a beat':
   k<5?'Next phrase · '+blacksEn[k]:k<9?'Mute or restore part '+(k-4):k===9?'Restore all parts':'Hold to keep strumming · ['
  ):el.dataset.zh)
 }
}
const helpEn={1:'K1–K4 adjust volume · EDIT again for instruments',2:'OCT − / + select · Tap SAVE to store, hold to load · HOME exits',3:'K1–K4 change instruments · GLO returns to arranging',4:'Tap HOME for the guide · Hold for 中文',5:'Hold HOME for 中文',6:'Scan to listen · ARP to return',7:'Gold dots follow the score · Hold FX to reset · GLO to arrange'}
function message(){
 let active=state[0]&1024
 const help=english?helpEn:{1:'转 K1–K4 调音量　·　再按 EDIT 换乐器',2:'OCT − / + 选位　·　短按 SAVE 存入，长按读取　·　HOME 退出',3:'转 K1–K4 换乐器　·　GLO 回到编曲',4:'按 HOME 查看速查　·　Hold HOME for English',5:'Hold HOME for English',6:'扫码听这一版　·　再按 ARP 返回',7:'金点随曲变化　·　再长按 FX 恢复推荐　·　GLO 回到编曲'}
 const warning=bookLocked?(english?'Could not load favorites. Original kept. New saves last only for this session.':'无法读取收藏，原数据已保留。新收藏仅本次有效'):''
 $('#hint').textContent=failure||warning||help[state[9]]||hover||(english?
  (state[21]?'Opening strum · Touch any control to take over':active?
   titlesEn[state[2]]+'  /  Phrase '+(state[3]+1)+' of 30  ·  '+['Cantabile','Drone','Pulse'][state[6]]:'Press PLAY or Space to begin'):
  state[21]?'拂弦　·　按键或转动旋钮即可接手':active?
  titles[state[2]]+'　／　第 '+(state[3]+1)+' 句，共 30 句　·　'+['弦歌','长吟','击节'][state[6]]:
  '按 PLAY 或空格开始')
 $('#pilot').classList.toggle('on',!!active)
}
function paint(data){
 const {lcd,state:values}=data
 for(let i=0;i<57600;i++){
  let px=lcd[i],j=i*4
  screenPixels.data[j]=(px>>11)*255/31;screenPixels.data[j+1]=((px>>5)&63)*255/63
  screenPixels.data[j+2]=(px&31)*255/31;screenPixels.data[j+3]=255
 }
 ctx.putImageData(screenPixels,0,0)
 state=values
 localize(!!(state[20]&512))
 const link=$('#share')
 link.hidden=!data.url
 canvas.classList.toggle('qr',!!data.url)
 if(data.url){
  // The preview and offline bundle ship a sibling player. Keep the device QR unchanged.
  const here=globalThis.location
  const bundled=here?.protocol==='file:'||here?.hostname?.endsWith('.chatgpt.site')
  const target=bundled?'./l.html'+data.url.slice(data.url.indexOf('#')):data.url
  if(link.getAttribute('href')!==target)link.setAttribute('href',target)
 }else if(link.href)link.removeAttribute('href')
 if(data.bookError)bookLocked=true
 if(data.saved&&!state[11]){
  book=null
  lastStart=JSON.stringify([state[20],state[4]>>>0])
  try{localStorage.removeItem('liushang.fm1.book.v1');localStorage.removeItem(bookKey);localStorage.removeItem(resumeKey);bookLocked=false;failure=''}
  catch{failure=english?'Could not clear browser storage.':'未能清除浏览器存储'}
 }else if(data.saved&&!bookLocked){
  book=data.saved
  try{localStorage.setItem(bookKey,JSON.stringify(book));failure=''}
  catch{failure=english?'Storage unavailable. Slots last until you close this page.':'浏览器未允许存储，收藏仅本次有效'}
 }
 const reset=state[9]===2&&!(state[0]&1024)
 $('#b11 small').textContent=reset?(english?'Reset':'清空'):(english?actionsEn[11][0]:'再演绎')
 $('#b11').title=reset?(english?'Tap, then hold REC for 2 seconds to clear all slots and startup memory':'短按后再按住 REC 两秒，清空全部收藏和启动记忆'):(english?actionsEn[11][1]:actions[11][2])
 $('#b11').setAttribute('aria-label','REC · '+$('#b11').title)
 $('#b12 small').textContent=state[9]===2?(english?'Prev':'上一位'):''
 $('#b13 small').textContent=state[9]===2?(english?'Next':'下一位'):''

 const next=JSON.stringify([state[20],state[4]>>>0])
 if(lastStart!==next){
  lastStart=next
  try{localStorage.setItem(resumeKey,next)}catch{}
 }
 $$('.action').forEach(el=>el.classList.toggle('lit',!!(state[0]>>el.dataset.k&1)))
 $$('.pad').forEach(el=>el.classList.toggle('lit',!!(state[1]>>el.dataset.k&1)))
 $('#b10 small').textContent=state[0]&1024?(english?'Pause':'暂停'):(english?'Play':'播放')
 $('#b6 small').textContent=state[9]===4||data.full?(english?'Guide':'速查'):''
 $('#welcome').disabled=!!(state[0]&1024||state[9]||state[21]||state[22]||state[23])
 for(let i=0;i<4;i++){
  const knob=$('#e'+(i+3))
  if(state[9]===7){
   const label=(english?['Space','Size','Echo','Shimmer']:['混响','大小','回声','泛音'])[i]
   knob.style.setProperty('--rot',(state[15+i]*2.6-130)+'deg')
   knob.querySelector('small').textContent=label
   knob.setAttribute('aria-label','K'+(i+1)+' · '+label)
   continue
  }
  const label=data.names?decodeName.decode(data.names[i]):english?turnsEn[i+3][0]:turns[i+3][1]
  knob.querySelector('small').textContent=label
  knob.setAttribute('aria-label',turns[i+3][0]+' · '+(english?(state[28]?'Instrument · '+label:data.names?label+' volume':turnsEn[i+3][1]):state[28]?'换乐器 · '+label:data.names?label+'音量':turns[i+3][2]))
 }
 message()
}
const worklet=$('#audio').textContent
function localSynth(){return synth(moduleData,seed,paint,mode,book)}
async function start(){
 ac=new AudioContext({sampleRate:44100,latencyHint:'interactive'})
 await ac.resume()
 if(ac.sampleRate!==44100)throw Error('44.1 kHz')
 if(ac.audioWorklet){
  const url=URL.createObjectURL(new Blob([worklet],{type:'text/javascript'}))
  try{
   await ac.audioWorklet.addModule(url)
   sound=new AudioWorkletNode(ac,'fm1',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],processorOptions:{module:moduleData,seed,mode,book}})
   send=data=>sound.port.postMessage(data)
   sound.port.onmessage=e=>paint(e.data)
  }catch(err){console.warn('AudioWorklet unavailable',err)}
  finally{URL.revokeObjectURL(url)}
 }
 if(!send){
  const core=localSynth()
  sound=ac.createScriptProcessor(1024,0,2)
  sound.onaudioprocess=e=>core.block([e.outputBuffer.getChannelData(0),e.outputBuffer.getChannelData(1)])
  send=core.input
 }
 pending.forEach(send);pending=[]
 sound.connect(ac.destination)
}
function dispatch(...cmd){
 if(!contextStarted)contextStarted=start().catch(err=>{
  failure=english?'Audio unavailable. Try the latest Chrome or Safari.':'无法启动音频，请用当前版本的 Chrome 或 Safari 打开'
  console.error(err);message()
 })
 if(ac?.state==='suspended')ac.resume()
 if(send)send(cmd);else pending.push(cmd)
}
function element(root,name,cls,content){
 const e=document.createElement(name)
 e.className=cls;e.innerHTML=content;root.append(e);return e
}
function tip(e,text){
 e.setAttribute('aria-label',text)
 const enter=()=>{hover=e.getAttribute('aria-label');message()},leave=()=>{hover='';message()}
 e.addEventListener('pointerenter',enter)
 e.addEventListener('pointerleave',leave)
 e.addEventListener('focus',enter);e.addEventListener('blur',leave)
}
const pointers=new Map,pressed=new Map
function bind(e,kind,id){
 e.dataset.k=id
 const edge=down=>{
  if(e.classList.contains('down')===down)return
  e.classList.toggle('down',down);dispatch(kind,id,+down)
 }
 e.press=edge
 e.onpointerdown=ev=>{
  if(ev.button!==0)return
  ev.preventDefault();e.setPointerCapture(ev.pointerId)
  pointers.set(ev.pointerId,e);edge(true)
 }
 e.onpointerup=e.onpointercancel=e.onlostpointercapture=ev=>{
  if(pointers.delete(ev.pointerId))edge(false)
 }
 e.onclick=ev=>{if(!ev.detail){edge(true);setTimeout(()=>edge(false),120)}}
}
turns.forEach(([label,cn,help],i)=>{
 const side=i<3||i===7
 const e=element($(side?'#left':'#right'),'button','knob','<strong>'+label+'</strong><span class="ring"><i></i></span><small>'+cn+'</small>')
 e.id='e'+i;tip(e,label+' · '+help)
 if(side){
  e.style.left=(i===7||i===2?0:108)+'px'
  e.style.top=(i===1||i===2?124:-3)+'px'
 }else e.style.left='calc('+((i-3+.5)*25)+'% - 53px)'
 let rot=[20,-30,40,59,-22,29,-38,42][i],y
 const update=()=>e.style.setProperty('--rot',rot+'deg')
 update()
 e.adjust=n=>{
  if(i===7){
   master=Math.min(100,Math.max(0,master+n*2));rot=master*2.65-132;dispatch(3,0,master)
   hover='MASTER · '+master+'%';message()
  }else{rot+=n*(i===1||i===2?23:6);dispatch(0,i,n)}
  update()
 }
 e.onpointerdown=ev=>{ev.preventDefault();e.setPointerCapture(ev.pointerId);y=ev.clientY}
 e.onpointermove=ev=>{
  if(!e.hasPointerCapture(ev.pointerId))return
  const choosing=i>=3&&i<=6&&(state[28]||state[9]===7)
  let step=i===1||i===2||choosing?19:4,d=Math.trunc((y-ev.clientY)/step)
  if(d){y-=d*step;e.adjust(d)}
 }
 e.addEventListener('wheel',ev=>{ev.preventDefault();e.adjust(-Math.sign(ev.deltaY))},{passive:false})
 e.onkeydown=ev=>{
  if(state[9]!==2&&ev.key.startsWith('Arrow')){ev.preventDefault();ev.stopPropagation();e.adjust(['ArrowUp','ArrowRight'].includes(ev.key)?1:-1)}
 }
})
const left=element($('#left'),'div','keys',''),right=element($('#right'),'div','keys','')
actions.forEach(([label,cn,help],i)=>{
 const e=element(i>11?left:right,'button','action',label+'<small>'+cn+'</small>')
 e.id='b'+i;bind(e,1,i);tip(e,label+' · '+help)
})
for(let i=0;i<27;i++){
 const j=white.indexOf(i),k=black.indexOf(i),dark=k>=0
 const e=element($('#pads'),'button','pad'+(dark?' black':''),dark?'<span>'+blacks[k]+'</span><small>'+darkKeys[k]+'</small>':keys[j])
 e.id='p'+i;bind(e,2,i)
 tip(e,dark?k<5?'下一句进入「'+blacks[k]+'」':k<9?'切换声部 '+(k-4):k===9?'恢复合奏':'拂弦 · 轻点四音，按住往返，松手收音 · [':'白键 '+(j+1)+' · 弹两三个音，松手一拍')
 e.dataset.zh=e.getAttribute('aria-label')
}
function resize(){
 const mobile=matchMedia('(max-width:620px)').matches
 const scale=$('#fit').clientWidth/(mobile?592:1120)
 $('#panel').style.transform='scale('+scale+')'
 $('#fit').style.height=(mobile?1075:644)*scale+'px'
 $$('.pad').forEach(el=>{
  const i=+el.dataset.k,j=white.indexOf(i)
  const pos=j>=0?j:white.findIndex(n=>n>i)-.5
  el.style.left=((mobile?35:65.7)*pos+(mobile?0:1))+'px'
  el.style.top=(j<0?0:mobile?148:113)+'px'
 })
}
const manual=$('dialog')
$('#welcome').onclick=()=>dispatch(4,0,1)
$('#manual').onclick=()=>manual.showModal()
manual.onclick=ev=>{if(ev.target===manual&&ev.clientX<manual.getBoundingClientRect().left)manual.close()}
document.addEventListener('keydown',e=>{
 if(manual.open||e.ctrlKey||e.metaKey||e.altKey||e.repeat)return
 if(e.key==='?'){manual.showModal();return}
 if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
  e.preventDefault()
  if(state[9]===2){
   const key=$(e.key==='ArrowLeft'?'#b12':'#b13')
   key.press(true);key.press(false)
  }else $('#e2').adjust(e.key==='ArrowLeft'?-1:1)
  return
 }
 const k=keyboardKey(e),i=keys.indexOf(k),j=darkKeys.indexOf(k)
 const el=i>=0?$('#p'+white[i]):j>=0?$('#p'+black[j]):controls[k]!=null?$('#b'+controls[k]):null
 if(!el)return
 e.preventDefault();el.press(true);pressed.set(e.code,el)
})
document.addEventListener('keyup',e=>{pressed.get(e.code)?.press(false);pressed.delete(e.code)})
window.addEventListener('blur',()=>{
 for(const el of [...pressed.values(),...pointers.values()])el.press(false)
 pressed.clear();pointers.clear()
})
window.addEventListener('resize',resize)
resize();localSynth().frame()
