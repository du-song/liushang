// SPDX-License-Identifier: AGPL-3.0-only
// A version is a title, a 32-bit seed and the settings that affect the score.
// Never publish microphone/keyboard input, language, playback position or ambience.
const routes=['free','meihua','yuqiao','pingsha','liangxiao','jishan','qiusai','liushui','jiukuang','xiaoxiang','guangling','puan','yangguan','chunxue']
const seedText=n=>n.toString(36).toUpperCase().padStart(7,'0')
const opening=n=>n%source.length
function newSeed(){
 let n
 do n=crypto.getRandomValues(new Uint32Array(1))[0]
 while(cfg&&(n===cfg.seed||opening(n)===cfg.offset))
 return n
}
const keysV=['palette','size','first','bpm','weave','density','variation','ornament','space','fidelity','memory']
function defaults(origin,seed,palette){
 const c=recommendations(origin,palette)
 return {...c,origin,seed,offset:opening(seed),song:true,lead:c.first,fidelity:70,free:false,live:Math.min(c.palette?0:2,c.size-1)}
}
function settings(c){
 return [1,+c.song,...keysV.map(k=>c[k]),...c.voices,...c.vol,...c.mute.map(Number)]
}
function address(c){
 const head=routes[c.origin]+'/'+seedText(c.seed)
 const bytes=settings(c)
 if(bytes.join()===settings(defaults(c.origin,c.seed)).join())return head
 const payload=btoa(String.fromCharCode(...bytes)).replaceAll('+','-').replaceAll('/','_').replace(/=+$/,'')
 return head+'.'+payload
}
function decode(key){
 const match=/^([a-z]+)\/([A-Z0-9]{7})(?:\.([a-zA-Z0-9_-]{34}))?$/.exec(key)
 if(!match)return null
 const [,route,s,extra]=match,origin=routes.indexOf(route),seed=parseInt(s,36)
 if(origin<0||seed>0xffffffff)return null
 const c=defaults(origin,seed)
 if(!extra)return c
 const bytes=Array.from(atob(extra.replaceAll('-','+').replaceAll('_','/')),ch=>ch.charCodeAt(0))
 if(bytes.length!==25||bytes[0]!==1||bytes[1]>1)return null
 c.song=!!bytes[1]
 keysV.forEach((k,i)=>c[k]=bytes[i+2])
 const a=2+keysV.length
 c.voices=bytes.slice(a,a+4);c.vol=bytes.slice(a+4,a+8);c.mute=bytes.slice(a+8).map(Boolean)
 if(c.size<1||c.size>4||c.palette>2||c.first>1||c.first>=c.size||c.bpm<44||c.bpm>132||c.weave>3||
   bytes.slice(7,a).some(n=>n>100)||c.vol.some(n=>n>100)||bytes.slice(a+8).some(n=>n>1))return null
 c.live=Math.min(c.palette?0:2,c.size-1);c.lead=c.first
 for(let t=0;t<4;t++)if(!instrumentList(t,c).some(([id])=>id===c.voices[t]))return null
 return address(c)===key?c:null
}
const storeKey='liushang.pieces.1',historyKey='liushang.previous.1'
function readList(store,key,limit){
 try{
  const items=JSON.parse(window[store].getItem(key)||'[]')
  return items.filter(x=>x&&typeof x.key==='string'&&decode(x.key)&&Number.isFinite(x.date)).slice(0,limit)
 }catch{return []}
}
let pieces=readList('localStorage',storeKey,50),previous=readList('sessionStorage',historyKey,10)
let appliedScore=null
function scoreFor(c){
 if(!c.song)return null
 return appliedScore?.key===address(c)?appliedScore.score:River.score(c,source)
}
function checkpoint(){
 if(!cfg)return
 const key=address(cfg)
 if(previous[0]?.key===key)return
 previous.unshift({key,date:Date.now()})
 previous.length=Math.min(10,previous.length)
 keepHistory()
}
function keepHistory(){
 try{sessionStorage.setItem(historyKey,JSON.stringify(previous))}catch{}
 $('#previous').disabled=!previous.length
}
let pendingURL,dragging=false
document.addEventListener('pointerdown',e=>{dragging=e.target.matches('input[type=range]')})
for(const event of ['pointerup','pointercancel','blur'])window.addEventListener(event,()=>{
 if(dragging){dragging=false;versionUI()}
})
window.addEventListener('storage',e=>{
 if(e.key===storeKey||e.key===null){
  pieces=readList('localStorage',storeKey,50)
  versionUI()
  if(!$('#shelf').hidden)shelf()
 }
})
// A shared URL always wins. A bare visit restores just the title, style,
// playback mode and seed, leaving temporary performance settings out.
const startupKey='liushang.start.1'
let lastStart=''
function startup(){
 try{
  const {origin,seed,palette,song}=JSON.parse(localStorage.getItem(startupKey))
  if(Number.isInteger(origin)&&origin>=0&&origin<routes.length&&seed===(seed>>>0)&&
     Number.isInteger(palette)&&palette>=0&&palette<3&&typeof song==='boolean')
   return {...defaults(origin,seed,palette),song}
 }catch{}
 return {...defaults(0,newSeed()),song:false}
}
function versionUI(){
 if(!cfg)return
 const {origin,seed,palette,song}=cfg
 const start=JSON.stringify({origin,seed,palette,song})
 if(lastStart!==start){
  lastStart=start
  try{localStorage.setItem(startupKey,start)}catch{}
 }
 const key=address(cfg),saved=pieces.some(item=>item.key===key)
 $('#previous').disabled=!previous.length
 $('#seed').textContent='#'+seedText(cfg.seed)
 $('#seed').title=L('查看或输入种子','View or enter a seed')
 $('#seed').setAttribute('aria-label',L('种子 ','Seed ')+seedText(cfg.seed))
 $('#capture span').textContent=saved?L('已收藏','Saved'):L('收藏','Save')
 $('#capture').setAttribute('aria-pressed',String(saved))
 $('#capture').title=saved?L('从收藏移除','Remove from favorites'):cfg.song?L('收藏整曲','Save this piece'):L('收藏漫游起点','Save this Flow starting point')
 $('#capture').setAttribute('aria-label',$('#capture').title)
 $('#library').title=L('我的收藏','Favorites')+' ('+pieces.length+')'
 $('#library').setAttribute('aria-label',$('#library').title)
 clearTimeout(pendingURL)
 if(location.hash!=='#'+key){
  const write=()=>{try{history.replaceState(null,'','#'+key)}catch{}}
  // Limit history writes while dragging a slider (especially Safari).
  if(dragging)pendingURL=setTimeout(write,140)
  else write()
 }
}
function persist(){
 try{localStorage.setItem(storeKey,JSON.stringify(pieces));return true}catch{return false}
}
function saveList(msg){
 const ok=persist()
 versionUI()
 notice(ok?msg:L('浏览器存储不可用，改动仅本页有效','Storage unavailable. Changes last until reload.'))
}
$('#capture').onclick=()=>{
 const key=address(cfg),i=pieces.findIndex(x=>x.key===key)
 if(i>=0){
  pieces.splice(i,1)
  saveList(L('已从收藏移除','Removed from favorites'))
 }else{
  if(pieces.length>=50)return notice(L('收藏已满，请先移除一首','Remove a favorite to make room'))
  pieces.unshift({key,date:Date.now(),score:scoreFor(cfg)})
  saveList(cfg.song?L('已收藏整曲','Piece saved'):L('已收藏漫游起点','Flow starting point saved'))
 }
}
function recall(item,play=false){
 const c=decode(item.key)
 if(!c)return
 // A saved score is trusted only if it matches the validated version.
 const score=c.song?River.score(c,source):null
 appliedScore=score?{key:item.key,score:JSON.stringify(item.score)===JSON.stringify(score)?item.score:score}:null
 loadArrangement(c.origin,null,c)
 if(play&&!playing)run(true)
}
$('#previous').onclick=()=>{
 const entry=previous.shift()
 if(!entry)return
 keepHistory()
 recall(entry)
}
function closeMenus(){
 for(const id of ['library','more']){
  const b=$('#'+id)
  b.setAttribute('aria-expanded','false')
  $('#'+b.getAttribute('aria-controls')).hidden=true
 }
}
function shelf(){
 const list=$('#shelf')
 list.replaceChildren()
 const add=(parent,tag,txt)=>{
  const el=document.createElement(tag);el.textContent=txt;parent.append(el);return el
 }
 add(list,'h3',L('我的收藏','Favorites')+' · '+pieces.length)
 add(list,'p',L('保存在此浏览器。点曲名从头播放。','Saved in this browser. Tap a title to play from the start.'))
 for(const item of pieces){
  const c=decode(item.key)
  const row=add(list,'div','');row.className='row'
  const play=add(row,'button','');play.className='item'
  add(play,'strong',titleOf(c.origin)+' · #'+seedText(c.seed))
  const palette=L(['弦歌','长吟','击节'],['Cantabile','Drone','Pulse'])[c.palette]
  add(play,'small',(c.song?palette:L('漫游','Flow'))+' · '+c.bpm+' BPM · '+new Date(item.date).toLocaleDateString(zh?'zh-CN':'en'))
  play.title=c.voices.slice(0,c.size).map((z,i)=>names(i,z)).join(' · ')
  if(item.key===address(cfg))play.setAttribute('aria-current','true')
  play.onclick=()=>{closeMenus();if(item.key!==address(cfg))checkpoint();recall(item,true)}
  const action=(n,title,fn)=>{
   const b=add(row,'button','');b.innerHTML=icon(n);b.title=title;b.setAttribute('aria-label',title);b.onclick=fn
   return b
  }
  action('link',L('复制链接','Copy link'),()=>copyLink(item.key))
  if(c.song)action('save',L('下载 MP3','Download MP3'),()=>{closeMenus();exportPiece({...c,ambient:cfg.ambient})})
  const remove=action('trash',L('移除','Remove'),()=>{
   remove.textContent=L('移除？','Remove?')
   remove.onclick=()=>{pieces=pieces.filter(x=>x!==item);saveList(L('已移除','Removed'));shelf()}
  })
 }
}
for(const id of ['library','more']){
 const b=$('#'+id),panel=$('#'+b.getAttribute('aria-controls'))
 b.onclick=()=>{
  const open=panel.hidden
  closeMenus()
  if(!open)return
  if(id==='library')shelf()
  panel.hidden=false;b.setAttribute('aria-expanded','true')
  panel.querySelector('button')?.focus({preventScroll:true})
 }
}
document.addEventListener('pointerdown',e=>{if(!e.target.closest('#library,#more,.popup'))closeMenus()})
document.addEventListener('focusin',e=>{if(!e.target.closest('#library,#more,.popup'))closeMenus()})
document.addEventListener('keydown',e=>{
 if(e.key==='Escape'){
  const opener=$('.transport [aria-expanded=true]')
  closeMenus();opener?.focus()
 }
})
async function copyLink(key){
 const url=location.href.split('#')[0]+'#'+key
 try{await navigator.clipboard.writeText(url);notice(L('已复制版本链接','Version link copied'))}
 catch{
  closeMenus()
  modal(L('复制链接','Copy link'),'<input class="linkBox" readonly>')
  const field=$('.linkBox');field.value=url;field.select()
 }
}
$('#copy').onclick=()=>{closeMenus();copyLink(address(cfg))}
$('#seed').onclick=()=>{
 const code=seedText(cfg.seed)
 modal(L('演绎种子','Version seed'),'<p>'+L('同一首曲子用相同的种子和设置，就能重现同一版。分享链接会带上编配设置，不含环境声和跟弹。','The same title, seed and settings recreate the same arrangement. Links include the arrangement, excluding ambience and live playing.')+'</p><form id="seedForm" class="row"><input id="code" maxlength="7" required pattern="[a-zA-Z0-9]{1,7}" autocomplete="off" spellcheck="false"><button>'+L('应用','Apply')+'</button></form><p id="badCode" role="status"></p><button id="shareVersion">'+icon('link')+L('复制版本链接','Copy version link')+'</button>')
 const field=$('#code');field.value=code;field.setAttribute('aria-label',L('种子','Seed'));field.select()
 $('#shareVersion').onclick=()=>copyLink(address(cfg))
 $('#seedForm').onsubmit=e=>{
  e.preventDefault()
  const n=parseInt(field.value,36)
  if(!Number.isInteger(n)||n>0xffffffff){$('#badCode').textContent=L('请输入 0000000 到 1Z141Z3 之间的种子','Enter a seed from 0000000 to 1Z141Z3');return}
  $('#dialog').close()
  if(n!==cfg.seed)regenerate(n)
 }
}
function openExample(){
 const raw=location.hash.slice(1)
 if(!cfg&&!raw){
  const saved=startup()
  loadArrangement(saved.origin,null,saved)
  return
 }
 const demos={matou:[5,1,2,39],lusheng:[5,1,2,41],rawap:[6,2,4,33],xun:[3,1,2,20],duo:[4,0,2],drone:[5,1,2],techno:[6,2,4]}
 const demo=Object.hasOwn(demos,raw)?demos[raw]:null
 const c=decode(raw),id=routes.indexOf(raw)
 if(cfg)checkpoint()
 if(c)recall({key:raw})
 else{
  loadArrangement(demo?.[0]??Math.max(0,id),demo)
  if(raw&&id<0&&!demo)notice(L('版本链接无效，已打开《曲水流觞》','Invalid version link. Opened Drifting Cups.'))
 }
}
