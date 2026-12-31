// SPDX-License-Identifier: AGPL-3.0-only
const $=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)]
const soundModule=new WebAssembly.Module(Uint8Array.from(atob('MODHERE'),c=>c.charCodeAt(0)))
const processor=PLAYERHERE,source=THEMESRC
const opt={module:soundModule,source}
const paths={
keys:'M2 5H22V19H2ZM7 5V13M12 5V13M17 5V13M9.5 13V19M14.5 13V19',
play:'M6 4Q6 2 8 3L21 11Q23 12 21 13L8 21Q6 22 6 20Z',pause:'M5 4H10V20H5ZM14 4H19V20H14Z',
sound:'M3 9H7L12 5V19L7 15H3ZM15.5 9Q18.5 12 15.5 15M18.5 6Q24 12 18.5 18',
mute:'M3 9H7L12 5V19L7 15H3ZM16 10L21 15M21 10L16 15',
back:'M9 5L3 11L9 17M4 11H15Q21 11 21 17V19',
more:'M4 11a1 1 0 1 0 0 2a1 1 0 1 0 0-2M12 11a1 1 0 1 0 0 2a1 1 0 1 0 0-2M20 11a1 1 0 1 0 0 2a1 1 0 1 0 0-2',
link:'M9 15L15 9M9 7L12 4A5 5 0 0 1 20 12L17 15M15 17L12 20A5 5 0 0 1 4 12L7 9',
stop:'M6 6H18V18H6Z',
help:'M22 12A10 10 0 1 1 2 12A10 10 0 1 1 22 12M9 9Q9 6 12 6.5C16 6.5 16 11 13 12Q12 12.5 12 14M12 17V17.2',
down:'M6 9L12 15L18 9',minus:'M5 12H19',plus:'M5 12H19M12 5V19',
loop:'M3 11V9Q3 6 6 6H20L17 3M20 6L17 9M21 13V15Q21 18 18 18H4L7 21M4 18L7 15',
capture:'M5 3H19V21L12 16L5 21Z',reset:'M4 10Q6 2 14 4A8 8 0 1 1 5 17M4 5V10H9',
shuffle:'M3 6H5C11 6 13 18 18 18H21L18 15M21 18L18 21M3 18H5Q8 18 10 15M14 9Q16 6 18 6H21L18 3M21 6L18 9',
wind:'M2 9H13A3 3 0 1 0 10 6M2 13H19A3 3 0 1 0 16 10M5 17H13A2.5 2.5 0 1 1 10.5 19.5',
wave:'M2 10V14M6 7V17M10 3V21M14 6V18M18 9V15M22 10V14',
close:'M5 5L19 19M19 5L5 19',save:'M12 3V16M7 11L12 16L17 11M4 16V21H20V16',
trash:'M3 6H21M6 6L7 21H17L18 6M9 6V3H15V6M10 10V17M14 10V17'}
function icon(n){return '<svg viewBox="0 0 24 24" fill="'+(['play','pause'].includes(n)?'currentColor':'none')+'" stroke="currentColor" stroke-width="'+(['play','pause'].includes(n)?0:1.75)+'" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="'+paths[n]+'"/></svg>'}
all('[data-icon]').forEach(x=>x.insertAdjacentHTML('afterbegin',icon(x.dataset.icon)))
// Display state is independent of the audio worklet and the transport.
let zh=navigator.language.toLowerCase().startsWith('zh')
try{
 const saved=localStorage.getItem('liushang.language')
 if(saved==='zh'||saved==='en')zh=saved==='zh'
}catch{}
const L=(cn,en)=>zh?cn:en
const instruments={0:'古筝',1:'二胡',2:'笛子',4:'古琴',5:'琵琶',6:'中阮',10:'箜篌',11:'扬琴',12:'编钟',14:'高胡',15:'中胡',17:'京胡',18:'箫',20:'埙',22:'笙',25:'葫芦丝',26:'巴乌',27:'大鼓',29:'木鱼',33:'低音热瓦普',35:'低音笙',39:'马头琴',41:'芦笙',42:'堂鼓',52:'口弦',53:'呼麦'}
const terms={
 入定:'Stillness',回转:'Returning',梵响:'Reverberation',一叠:'First verse',二叠:'Second verse',三叠:'Third verse',送别:'Farewell',劝酒:'A last cup',西出:'Westward',合尾:'Shared close',翻花:'Flourish',
 初引:'First notes',遥应:'Distant reply',引入:'Lead-in',呈示:'Statement',接尾:'Pickup',换尾:'New ending',对句:'Answer',合流:'Confluence',半收:'Half close',移位:'Sequence',倒影:'Reflection',拆句:'Fragments',接龙:'Relay',回望:'Looking back',渐起:'Rising',催拍:'Quickening',追逐:'Chase',蓄势:'Gathering',紧奏:'Urgency',高答:'High reply',叠进:'Overlap',极顶:'Crest',倾泻:'Torrent',收束:'Cadence',再现:'Reprise',余韵:'Resonance',归途:'Homeward',渐缓:'Easing',回声:'Echo',归音:'Close',
 一弄:'First bloom',二弄:'Second bloom',三弄:'Third bloom',折枝:'Bent branch',疏影:'Pale shadows',渔问:'Fisherman',樵答:'Woodcutter',问:'Call',答:'Reply',雁阵:'In flight',合阵:'Gathering',雁落:'Landing',轻拨:'Soft plucks',低语:'Whisper',慢弓:'Slow bow',悬月:'Moonrise',叹息:'Sigh',催吟:'Rising sigh',回叹:'Last sigh',长吟:'Long lament',涟漪:'Ripples',汇流:'Currents meet',奔流:'Rapids',飞瀑:'Waterfall',错步:'Stagger',回稳:'Steady again',水影:'Reflections',云起:'Clouds rise',云散:'Clouds part',慢商:'Lowered shang',应弦:'Strings answer',蓄锋:'Poised blade',屏息:'Held breath',奋击:'Strikes',裂帛:'Rending silk',顿止:'Sudden hush',余响:'Afterglow',归弦:'Open strings',自由:'Free',
 泛音:'Harmonic',吟猱:'Pitch shading',揉弦:'Vibrato',气震音:'Breath vibrato',滑音:'Slide',轮音:'Roll',轮指:'Finger roll',轻弹:'Light pluck',摇指:'Tremolo'
}
const term=k=>zh?k:terms[k]??k
const titleOf=id=>id?folios[id][zh?0:1]:L('曲水流觞','Drifting Cups')
const countNotes=n=>L(n+' 个音',n+' notes')
const fields=['密度','变化','技法','记忆']
const detail=i=>L(['控制伴奏疏密。调至零时只保留主旋律。','控制主题变形与经过音，漫游时影响接句。','控制技法出现的频率与力度。调至零时关闭主奏装饰。','跟弹的乐句在合奏中保留多久。'][i],desc[i])
const textureName=i=>L(['自动','托腔','穿插','接句'][i],['Auto','Sustain','Interlock','Relay'][i])
const notices={
 'Phrase forgotten':'已忘记乐句',
 'Fidelity changes next phrase':'下一句开始采用新的守意值','Press Play to hear the arrangement':'按播放试听','Raise Density to bring in the ensemble':'调高密度，让伴奏加入',
 'Audio stopped. Reload this file to restart the engine.':'声音已停止，请刷新页面。','Audio unavailable. Open the downloaded HTML in Chrome or Safari.':'无法播放，请用 Chrome 或 Safari 打开。','Looping this phrase':'正在循环本句','Variation resumed':'已退出循环',
 'Open this file in a browser with Web Audio.':'请使用支持 Web Audio 的浏览器。',
 'Could not render audio. Please try again.':'导出失败，请重试。'
}
function translate(){
 document.documentElement.lang=zh?'zh-Hans':'en'
 document.title=L('流觞 · 丝竹合奏','Liushang · SiZhu Ensemble')
 const set=(selector,cn,en)=>$(selector).textContent=L(cn,en)
 const aria=(selector,cn,en)=>$(selector).setAttribute('aria-label',L(cn,en))
 const label=(selector,cn,en)=>{
  // Keep the control, icon, counter and event listeners in place.
  const el=$(selector)
  const text=[...el.childNodes].find(n=>n.nodeType===3&&n.textContent.trim())
  if(text)text.textContent=L(cn,en)
 }
 set('#language','EN','中文')
 $('#language').lang=L('en','zh-Hans')
 $('#language').title=L('Switch to English','切换到中文')
 aria('#language','Switch to English','切换到中文')
 for(const entry of [
  ['.by','丝竹合奏','SiZhu Ensemble'],['#loop','循环本句','Loop phrase'],['#copy','复制链接','Copy link'],['#render','下载 MP3','Download MP3'],['#reset','恢复推荐','Reset'],['#jump','跟弹 ↓','Play along ↓'],['.faithful','守意','Fidelity'],['#spaceControls summary','空间','Space'],['.keys summary','跟弹','Play along'],['.sends label','混响','Reverb'],['.actions label','保留我的乐句','Keep my phrase']
 ])label(...entry)
 for(const entry of [
  ['#piece','整曲','Piece'],['#flow','漫游','Flow'],['#borrowTitle','借古','Borrowed Echoes'],['#folio','曲目','Pieces'],['.jpLabel b','母题','Theme'],['.ensemble h2','配器','Ensemble'],['.express h2','表现','Expression'],['#answer','应答','Answer'],['#free','自由弹奏','Free play'],['.take strong','我的乐句','Your phrase'],['#forget','忘记','Forget'],['#credits','关于与许可','About & licenses']
 ])set(...entry)
 for(const entry of [
  ['#gain','总音量','Master volume'],['#previous','上一版','Previous version'],['#more','更多','More'],['#guide','演奏指南','Playing guide'],['#shuffle','再演绎','Regenerate'],['#minus','减速','Slower'],['#plus','加速','Faster'],['#tempo','每分钟拍数','Beats per minute'],['#form .toggle','曲式','Form'],['#journey','跳到段落','Jump to section'],['#origins','母题','Theme'],['#digits','点简谱弹奏','Play the numbered score'],['#seats','声部数','Ensemble size'],['#palette','配器风格','Ensemble style'],['#techGuide','技法说明','Technique guide'],['#weave','合奏方式','Ensemble texture'],['#air','环境声','Ambience'],['#reverb','混响','Reverb'],['#lead','跟弹乐器','Live instrument'],['.modes .toggle','跟弹模式','Playing mode'],['#keyboard','跟弹','Play along'],['#close','关闭','Close'],['#loop','循环本句','Loop phrase']
 ])aria(...entry)
 $('#shuffle>span').innerHTML=L('再演绎','Regen<span class="long">erate</span>')
 $('#guide').title=L('演奏指南','Playing guide')
 $('#reset').title=L('恢复本曲推荐设置','Restore this title’s settings')
 $('#render').title=L('下载整曲，不含跟弹和回复','Download the piece without live input or replies')
 $('#previous').title=L('上一版','Previous version')
 $('#more').title=L('更多','More')
 listenLabel()
 versionUI()
 $('#loop').title=loopTitle(pinned)
 all('#origins button').forEach((b,i)=>{b.textContent=titleOf(i);b.title=i?folios[i][zh?1:0]:titleOf(i)})
 all('#chapters button').forEach((b,i)=>{b.textContent=stages[i][zh?0:1];b.title=L('跳到','Jump to ')+b.textContent})
 all('#seats button').forEach((b,i)=>{b.textContent=L(['独奏','二重','三重','四重'][i],['Solo','Duo','Trio','Quartet'][i]);b.title=b.textContent})
 all('#palette button').forEach((b,i)=>{
  b.textContent=L(['弦歌','长吟','击节'][i],['Cantabile','Drone','Pulse'][i])
  b.title=L(['弹拨与拉弦或吹管对话，四重加入衬奏','低音铺底，三重加吹管，四重加编钟','低声部切分，三重加长音，四重加打击'][i],['Plucks trade phrases with strings or winds','Sustained bass, with winds and bells in larger groups','Syncopated bass, with a drone and drum in larger groups'][i])
 })
 all('#weave button').forEach((b,i)=>{b.textContent=textureName(i);b.title=L(['跟随乐句','长音托住主旋律','声部交错进入','接续上一句'][i],['Follow the phrase','Sustain beneath the melody','Alternate attacks','Answer the phrase'][i])})
 all('#air option').forEach((x,i)=>x.textContent=L(['关闭环境声','竹林','细雨','水岸','草原','大漠','山泉','庭院','夜色'][i],['Ambience off','Bamboo','Rain','Shore','Steppe','Desert','Spring','Courtyard','Night'][i]))
 params.forEach((key,i)=>{
  $('label[for="'+key+'"] span').textContent=L(fields[i],key[0].toUpperCase()+key.slice(1))
  $('#'+key).title=detail(i)
 })
 $('#notice').style.opacity=0
 arc()
 if(!cfg)return
 // Repaint labels only. Do not initialize a new worklet or send a seek.
 $('#silence').setAttribute('aria-label',muteLabel(!muted&&+$('#gain').value))
 playLabel(playing)
 all('#mix select').forEach((sel,t)=>{sel.innerHTML=options(t);sel.value=cfg.voices[t];sel.refreshLabels()})
 if(theme)$('#takeInfo').textContent=$('#noteCount').textContent=countNotes(theme.length)
 $('#digits').removeAttribute('data-origin')
 borrowUI();inputHint();summaries();cue();showFocus();timeline()
 all('#arc>span').forEach((x,i)=>x.classList.toggle('on',i===plan?.phase))
}
$('#language').onclick=()=>{
 zh=!zh
 try{localStorage.setItem('liushang.language',L('zh','en'))}catch{}
 translate()
}

const symbols=[
'M3 26L26 7L34 11L11 31Z M3 26V29L11 34L34 14V11M7 23L15 27M23 10L30 14M7 27L28 9M9 29L31 10M13 20L14 17M17 19L18 16M21 18L22 15',
'M15 3L21 4L18 26M17 3L15 25M14 9L23 10M14 13L23 14M9 26L16 23L24 25V32L17 35L9 32ZM9 26L17 28L24 25M17 28V35M2 25Q17 17 34 18M2 25L34 18',
'M3 29L29 3L33 7L7 33ZM7 25L11 29M9 23L13 27M26 6L30 10M23 11L24 12M20 14L21 15M17 17L18 18M14 20L15 21M8 32V35H14',
'M8 24L25 22L26 29Q24 35 15 33L9 31ZM9 24V10H12V24M13 23V5H16V23M17 22V2H20V22M21 22V9H24V22M25 25L33 19V22L26 29M13 28L21 27']
const voices=[[[0,'Guzheng'],[4,'Guqin'],[5,'Pipa'],[6,'Ruan'],[11,'Yangqin']],[[1,'Erhu'],[15,'Zhonghu'],[14,'Gaohu'],[17,'Jinghu']],[[2,'Dizi'],[18,'Xiao'],[20,'Xun'],[25,'Hulusi']],[[22,'Sheng'],[26,'Bawu'],[10,'Konghou'],[6,'Ruan'],[11,'Yangqin'],[12,'Bells']]]
const names=(t,k)=>zh?instruments[k]??'—':voices[t].find(x=>x[0]===k)?.[1]??[...voices.flat(),...Object.values(colours).flat()].find(x=>x[0]===k)?.[1]??'—'
const params=['density','variation','ornament','memory'],desc=['How much space the ensemble fills around the lead. Zero isolates the melody.','In Piece, vary the motif with inversions and passing notes. In Flow, change phrases and carry intervals across them.','How often and how strongly a single note is coloured. Zero turns off added ornaments.','How long your phrase stays in rotation, from 45 to 150 seconds']
const colors=['#447763','#af593c','#587b97','#a38146']
let at=0,ended=false
let theme=null,answer=null
let ctx,node,master,starting,playing=false,cfg,pinned=false,plan,elapsed=0,position=-1,currentKey,muted=false,timeout,token=0
function notice(msg){$('#notice').textContent=zh?notices[msg]??msg:msg;$('#notice').style.opacity=1;clearTimeout(timeout);timeout=setTimeout(()=>$('#notice').style.opacity=0,2750)}
function fill(x){x.style.setProperty('--v',x.value+'%')}
function send(m){node?.port.postMessage(m)}
function update(){versionUI();if(!node)preview();else{send({type:'set',cfg});showFocus()}}
function inputHint(status=''){
 const hint=$('#hint')
 const reply=answer&&playing&&!cfg.free
 hint.classList.toggle('active',!!(reply||status)&&playing&&!cfg.free)
 if(zh){
  const voice=names(cfg.live,cfg.voices[cfg.live])
  const prompt=status.startsWith('Listening')?'正在听你弹奏…':status.startsWith('Play')?'再弹一个音，等乐队回答。':status?parseInt(status)+' 个音，停一拍听回应。':''
  hint.textContent=cfg.free?'你来演奏'+voice+'，乐队不记录也不应答。':!playing?'按播放，再弹两个或更多音。':reply?names(answer.track,cfg.voices[answer.track])+(answer.kind==='answer'?'正在回应。':'正在重奏你的乐句。'):prompt||'弹两个或更多音，停一拍，听乐队回应。'
  return
 }
 const help=matchMedia('(max-width:740px)').matches?'':' Use the keys below or type A S D F G H J K L ;'
 hint.textContent=cfg.free?'You have the '+names(cfg.live,cfg.voices[cfg.live])+'. No replies or recording.'+help
   :!playing?'Press Play, then tap two or more keys.'+help
   :reply?names(answer.track,cfg.voices[answer.track])+(answer.kind==='answer'?' is answering your phrase.':answer.kind==='return'?' brings your theme back.':' is playing your phrase.')
   :status||'Play two or more notes, then leave a beat for an answer.'+help
}
matchMedia('(max-width:740px)').addEventListener('change',()=>inputHint())
function resetTrace(){
 all('#keyboard .echo').forEach(x=>x.classList.remove('echo'))
 all('#trace .heard').forEach(x=>x.classList.remove('heard'))
}
function showTheme(take){
 theme=take
 $('#takeInfo').textContent=take?countNotes(take.length):''
 $('#memoryBar').hidden=!take
 $('#memory').closest('label').hidden=!take
 $('#trace').replaceChildren()
 $('#trace').style.setProperty('--remaining','100%')
 if(!take){$('#keep').checked=false;return}
 $('#noteCount').textContent=countNotes(take.length)
 const length=take.at(-1).b
 const lo=Math.min(...take.map(e=>e.k)),span=Math.max(1,Math.max(...take.map(e=>e.k))-lo)
 for(const e of take){
  const bar=document.createElement('i')
  bar.style.cssText='left:'+100*e.a/length+'%;width:'+Math.max(1,100*(e.b-e.a)/length-1)+'%;top:'+23-(e.k-lo)*21/span+'px'
  $('#trace').append(bar)
 }
}
function modes(){
 $('#free').setAttribute('aria-pressed',String(!!cfg.free))
 $('#answer').setAttribute('aria-pressed',String(!cfg.free))
 inputHint()
}
function setMode(free){
 if(free===!!cfg.free)return
 release();cfg.free=free;modes();update()
}
$('#free').onclick=()=>setMode(true)
$('#answer').onclick=()=>setMode(false)
$('#forget').onclick=()=>{
 send({type:'forget'});showTheme(null);notice('Phrase forgotten')
}
const folios=[null,
 ["梅花三弄","Three Blooms","一弄定音，二弄移高，三弄归来","The plum theme blooms three times."],
 ["渔樵问答","Oar & Axe","问句收在哪，答句从哪接起","Fisher and woodcutter trade the last note."],
 ["平沙落雁","Geese Alight","雁阵错落，分批下行","Descending groups enter at a distance from each other."],
 ["良宵引","Night Prelude","轻声近奏，小步回旋","The line moves in small steps with a lighter accompaniment."],
 ["箕山秋月","Autumn Moon","高音悬停，低处留响","A high note hangs over Mount Ji."],
 ["秋塞吟","Border Lament","短倚长叹，渐紧再缓","Autumn sighs rise and fall at the frontier."],
 ["流水","Flowing Water","从涟漪到飞瀑，层层加密","Short ripples build into a cascade and recede."],
 ["酒狂","Drunken Revelry","三三二错步，撤鼓后回稳","3 + 3 + 2 slips across a steady beat."],
 ["潇湘水云","River Mist","高低声部缓移，相隔半句","High and low voices drift half a phrase apart."],
 ["广陵散","Hidden Blade","琴弦同音起势，堂鼓两短一长","Twin low notes. Two short beats, one long."],
 ["普庵咒","Temple Chant","借三回九转之意，低音贯穿，钟声分段","Nine turns over a low drone. Bells mark the returns."],
 ["阳关三叠","Westward","琴箫三叠，末一叠只留半句送别","Qin and xiao trade three verses. The farewell trails off."],
 ["阳春白雪","Spring Snow","琵琶翻花，阮接后拍，异句同收","Pipa flourishes and offbeat ruan replies share one ending."]
]
folios.forEach((_,i)=>{
 const b=document.createElement('button')
 b.setAttribute('aria-pressed',String(i===0))
 $('#origins').append(b)
})
$('#folio').onclick=()=>modal(L('借古 · 曲目','Borrowed Echoes · Pieces'),
 folios.slice(1).map(([title,en,about,enAbout])=>
  '<p><b>'+L(title,en)+'</b><br>'+L(about+'。',enAbout)+'</p>').join(''))
const baseKeys=[60,62,64,67,69,72,74,76,79,81]
let scale=baseKeys
const degree=i=>({0:5,2:6,5:1,7:2,9:3})[scale[i]%12]
const octave=i=>{
 const tonic=[1,4,12,13].includes(cfg.origin)?65:53
 return scale[i]<tonic?'low':scale[i]>=tonic+12?'high':''
}
function digit(i){
 return '<b class="num '+octave(i)+'">'+degree(i)+'</b>'
}
function bindNote(b,i){
 b.onpointerdown=e=>{b.setPointerCapture(e.pointerId);press(i)}
 b.onlostpointercapture=()=>release(i)
 b.onkeydown=e=>{if(['Enter',' '].includes(e.key)&&!e.repeat){e.preventDefault();e.stopPropagation();press(i)}}
 b.onkeyup=e=>{if(['Enter',' '].includes(e.key))release(i)}
}
function drawScore(){
 const id=cfg.origin
 const strip=$('#digits')
 if(strip.dataset.origin===String(id))return
 strip.dataset.origin=id;strip.replaceChildren()
 scale=id?(id>=4?[48,50,53,55,57,60,62,65,67,69]:[50,53,55,57,60,62,65,67,69,72]).map(n=>n+([1,4,12,13].includes(id)?12:0)):baseKeys
 all('#keyboard button').forEach((b,i)=>{
  const k=scale[i],pitch='C D EF G A B'[k%12]+(Math.floor(k/12)-1)
  b.innerHTML=(id?digit(i):pitch)+'<span>'+keys[i].toUpperCase()+'</span>'
  b.setAttribute('aria-label',pitch+' · '+keys[i].toUpperCase())
  b.title=pitch
 })
 if(!id)return
 const notes=River.reading(id),slow=id===3,meter=River.meter(id)
 let cursor=0
 notes.forEach((k,j)=>{
  const i=scale.indexOf(k),b=document.createElement('button')
  b.innerHTML=digit(i);b.dataset.i=i
  b.classList.toggle('beat',meter[j]===4)
  b.dataset.a=cursor;cursor+=meter[j];b.dataset.b=cursor
  b.setAttribute('aria-label',(L(({high:'高音',low:'低音'})[octave(i)]??'',octave(i))+' '+degree(i)).trim()+' · '+keys[i].toUpperCase())
  b.title=L('弹奏','Play')+' · '+keys[i].toUpperCase()
  bindNote(b,i);strip.append(b)
 })
 for(let j=0;j<(slow?2:1);j++){
  const r=document.createElement('span')
  r.textContent='0';r.dataset.a=cursor+j*4;r.dataset.b=+r.dataset.a+4
  strip.append(r)
 }
 $('#digits').title=L('点数字试音，0 表示休止。','Tap a note to play. Zero marks a rest.')
}
function borrowUI(){
 $('#piece').setAttribute('aria-pressed',String(!!cfg.song))
 $('#flow').setAttribute('aria-pressed',String(!cfg.song))
 $('#journey').hidden=$('#render').hidden=!cfg.song
 $('#arc').hidden=!!cfg.song
 const f=cfg.fidelity
 const [stage,desc]=f===100?['原貌','Reference']:f>50?['变奏','Variation']:f===50?['化用','Contour']:f>0?['取意','Hint']:['自由','Free']
 $('#freq').textContent=zh?'100% 照奏母题，50% 保留起伏，0% 使用自由旋律。漫游时也控制母题出现的频率。':'100% plays the displayed subject. 50% follows the contour. 0% uses free material.'+(cfg.song?'':' Flow also changes how often the subject appears.')
 $('#fidelity').setAttribute('aria-valuetext',L(stage,desc)+' '+f+'%')
 $('#fidelity').title=$('#freq').textContent
 const id=cfg.origin
 all('#origins button').forEach((b,i)=>b.setAttribute('aria-pressed',i===id))
 $('#reference').hidden=!id;drawScore()
 $('#fidelity').value=cfg.fidelity
 $('#amount').value=f+'%'
 fill($('#fidelity'))
 $('#shuffle').title=id?L('保留曲名与混音，再演绎','Keep this title and mix'):L('保留混音，再演绎','Start a new arrangement with this mix')
}
function cue(){
 all('.guideNote, #digits .lit').forEach(x=>x.classList.remove('guideNote','lit'))
}
function restart(keep,begin=0){
 at=begin;ended=false
 release()
 elapsed=0;position=-1
 all('.tick').forEach(x=>x.style.display='none')
 stopSample();setPin(false);versionUI()
 borrowUI()
 if(node)send({type:'init',cfg,run:playing,keep,at});else preview()
}
// A new title and Reset start from exactly the same arrangement.
function restoreRecommended(id){
 release()
 prefs={};banks={};exampleMix=null
 cfg.origin=id;cfg.fidelity=70;cfg.free=false
 applyDefaults()
}
all('#origins button').forEach((b,id)=>b.onclick=()=>{
 if(cfg.origin!==id){checkpoint();restoreRecommended(id);cfg.seed=newSeed();cfg.offset=opening(cfg.seed)}
 restart(true)
})
$('#fidelity').oninput=e=>{
 cfg.fidelity=+e.target.value;borrowUI();summaries()
 if(pinned){setPin(false);send({type:'pin',on:false})}
 if(!playing)restart(true,cfg.song&&!ended?(plan?.serial??0):0)
 else update()
}
$('#fidelity').onchange=()=>notice(playing?'Fidelity changes next phrase':'Press Play to hear the arrangement')
function textureUI(){
 all('#weave button').forEach((b,i)=>{
  b.setAttribute('aria-pressed',String(i===cfg.weave))
  b.classList.toggle('current',!cfg.weave&&i>0&&i===plan?.mode)
 })
}
all('#weave button').forEach((button,weave)=>button.onclick=()=>{
 prefs.weave=cfg.weave=weave;textureUI();summaries()
 update()
 notice(cfg.density?textureName(weave):'Raise Density to bring in the ensemble')
})
function showFocus(){
 const g=River.focus(plan,cfg)
 const label=$('#feature')
 if(!g)label.classList.remove('lit')
 label.textContent=g?names(g.t,cfg.voices[g.t])+' · '+term(g.name):''
 label.title=g?term(g.name):L('本句未加技法','No added technique in this phrase')
 all('.note.featured').forEach(x=>x.classList.remove('featured'))
 if(g){
  const n=all('.notes')[g.t]?.querySelector('.note[data-a="'+g.a+'"]')
  if(n)n.classList.add('featured')
 }
}
$('#techGuide').onclick=()=>modal(L('演奏技法','Playing techniques'),L(
 '<p>主奏每句最多点染一处。小圆点标出位置，技法生效时名称会亮起。打开循环，把技法调到 0% 再听一遍。双击滑杆恢复推荐值。</p><p>古琴取泛音、吟猱，筝在长音摇指。琵琶和阮用轮指延续长拍，扬琴用轮音。胡琴在长音上渐入揉弦，上行时偶用滑音。吹管在句尾轻加气震。</p><p>《酒狂》撤鼓时琵琶轮指。《广陵散》用两次低音拨弦起势，堂鼓在高潮前连击。跟弹与应答保留原来的音符。</p>',
 '<p>A dot marks one featured note at most per phrase. Loop it, then set Ornament to 0% to compare. Double-click the slider to reset it.</p><p>Listen for harmonics and pitch shading on guqin, tremolo on guzheng, finger rolls on pipa and ruan, and mallet rolls on yangqin. Bowed strings glide into some rising notes. Wind players add breath vibrato near a cadence.</p><p>In Drunken Revelry the drum drops out for a pipa roll. In Hidden Blade the qin strikes twice on a low note and the drum doubles its strokes as the tension builds. Live notes and replies stay unadorned.</p>'))
const stages=[['引子','Prelude'],['主题','Theme'],['变奏','Variation'],['高潮','Climax'],['回归','Return']]
stages.forEach(([zh,en],i)=>{
 const b=document.createElement('button')
 b.onclick=()=>restart(true,River.chapters[i])
 $('#chapters').append(b)
})
for(const song of [true,false]){
 $(song?'#piece':'#flow').onclick=()=>{
  if(!!cfg.song===song)return
  cfg.song=song;restart(true)
 }
}
function timeline(){
 if(!cfg.song||!plan?.story)return
 const {section,title,start,total}=plan.story
 const cursor=Math.max(position,0),cuts=River.chapters
 const place=ended?total:start+cursor
 const part=ended?30:plan.serial+cursor/plan.length
 all('#chapters button').forEach((b,i)=>{
  b.setAttribute('aria-current',String(i===section))
  const filled=(part-cuts[i])/(cuts[i+1]-cuts[i])
  b.style.setProperty('--played',Math.max(0,Math.min(1,filled))*100+'%')
 })
 $('#phrase').textContent=ended?L('曲终','End'):term(title)+' · '+names(plan.lead,cfg.voices[plan.lead])
 $('#duration').textContent=clock(place*15/cfg.bpm)+' / '+clock(total*15/cfg.bpm)
}
function paint(d){
 if(d.ended){
  ended=true;transport(false);timeline()
  all('.note').forEach(x=>x.style.background='')
  notice(L('曲终 · 按播放再听一次','Press Play to hear it again'))
 }
 if(d.soundingTechnique!==undefined)$('#feature').classList.toggle('lit',!!d.soundingTechnique&&cfg.ornament>0)
 if(d.theme!==undefined)showTheme(d.theme)
 if(d.answer!==undefined){answer=d.answer;resetTrace();inputHint()}
 if(d.input!==undefined)inputHint(d.input)
 if(d.plan){
  plan=d.plan;cue();textureUI()
  if(plan.story&&at!==plan.serial){at=plan.serial;position=-1}
  timeline()
  all('#arc>span').forEach((x,i)=>x.classList.toggle('on',i===plan.phase))
  all('.notes').forEach((x,t)=>{
   x.querySelectorAll('.note').forEach(n=>n.remove())
   plan.events.filter(e=>e.t===t).forEach(e=>{
    const bar=document.createElement('span')
    bar.className='note';bar.style.cssText='left:'+100*e.a/plan.length+'%;width:'+Math.max(1,(e.b-e.a)*100/plan.length-.7)+'%;top:'+Math.max(1,Math.min(27,14-(e.k-(River.bed(cfg,t)?44:River.range(cfg.voices[t])[2]))*1.12))+'px'
    if(e.role)bar.classList.add('backing')
    bar.dataset.a=e.a;bar.dataset.b=e.b;x.append(bar)
   })
  })
 }
 if(d.plan)showFocus()
 if(d.step!=null){
  if(theme){
   $('#trace').style.setProperty('--remaining',100*d.remaining+'%')
   if(answer){
    resetTrace()
    const i=theme.findIndex(e=>d.cursor>=e.a&&d.cursor<e.b)
    if(i>=0){
     $('#trace').children[i]?.classList.add('heard')
     $('#keyboard').children[scale.indexOf(theme[i].k)]?.classList.add('echo')
    }
   }
  }
  all('.channel').forEach((row,t)=>row.classList.toggle('sounding',playing&&!!d.active[t]))
  position=d.step;elapsed=d.time;timeline()
  if(cfg.origin&&plan.origin===cfg.origin){
   all('#digits>*').forEach(x=>x.classList.toggle('lit',playing&&position>=x.dataset.a&&position<x.dataset.b))
   const active=$('#digits .lit')?.dataset.i
   all('#keyboard button').forEach((b,i)=>b.classList.toggle('guideNote',i===Number(active)))
  }
  all('.tick').forEach(x=>{x.style.left=position*100/plan.length+'%';x.style.display=playing?'block':'none'})
  all('.note').forEach(x=>x.style.background=playing&&position>=x.dataset.a&&position<x.dataset.b?'var(--accent)':'')
 }
}
const clock=v=>String(Math.floor(v/60)).padStart(2,0)+':'+String(Math.floor(v%60)).padStart(2,0)
const Mock=class{port={postMessage:()=>{}}}
const River=Function('AudioWorkletProcessor','registerProcessor',processor+';return River')(Mock,()=>{})
function preview(){const p=new River({processorOptions:opt});p.port.postMessage=paint;p.message({type:'init',cfg,run:false,at,pin:pinned,score:scoreFor(cfg)})}
async function ready(){
 if(!ctx){
  ctx=new AudioContext({sampleRate:44100,latencyHint:'interactive'})
  master=ctx.createGain();setGain()
  const comp=ctx.createDynamicsCompressor()
  comp.threshold.value=-7;comp.knee.value=6;comp.ratio.value=8;comp.attack.value=.003;comp.release.value=.15
  comp.connect(master).connect(ctx.destination)
  starting=(async()=>{
   if(!ctx.audioWorklet){
    const p=new River({processorOptions:opt})
    const stream=ctx.createScriptProcessor(1024,0,2)
    stream.onaudioprocess=e=>{
     const l=e.outputBuffer.getChannelData(0),r=e.outputBuffer.getChannelData(1)
     for(let i=0;i<l.length;i+=128)p.process([],[[l.subarray(i,i+128),r.subarray(i,i+128)]])
    }
    node={port:{postMessage:m=>p.message(structuredClone(m))},stream}
    p.port.postMessage=m=>paint(structuredClone(m))
    stream.connect(comp)
    send({type:'init',cfg,run:false,at,pin:pinned,score:scoreFor(cfg)})
    return
   }
   const url=URL.createObjectURL(new Blob([processor],{type:'text/javascript'}))
   try{await ctx.audioWorklet.addModule(url)}finally{URL.revokeObjectURL(url)}
   node=new AudioWorkletNode(ctx,'river',{numberOfInputs:0,outputChannelCount:[2],processorOptions:opt})
   node.port.onmessage=e=>paint(e.data)
   node.onprocessorerror=()=>notice('Audio stopped. Reload this file to restart the engine.')
   node.connect(comp)
   send({type:'init',cfg,run:false,at,pin:pinned,score:scoreFor(cfg)})
  })()
 }
 await Promise.all([ctx.resume(),starting])
}
const muteLabel=v=>v?L('总静音','Mute master'):L('取消总静音','Unmute master')
function setGain(){
 const v=muted?0:+$('#gain').value/100
 if(master)master.gain.setTargetAtTime(v,ctx.currentTime,.015)
 $('#silence').innerHTML=icon(v?'sound':'mute')
 $('#silence').setAttribute('aria-label',muteLabel(v))
}
$('#gain').oninput=e=>{muted=false;fill(e.target);setGain()}
$('#silence').onclick=()=>{if(+$('#gain').value===0){$('#gain').value=74;fill($('#gain'));muted=false}else muted=!muted;setGain()}
async function run(on){
 stopSample(false)
 try{await ready()}catch(e){console.error(e);notice('Audio unavailable. Open the downloaded HTML in Chrome or Safari.');return}
 if(on&&ended)restart(false)
 transport(on)
 send({type:'run',on})
}
function playLabel(on){
 const name=on?L('暂停','Pause'):L('播放','Play')
 $('#play').setAttribute('aria-label',name)
 $('#play').title=name+L('（空格）',' (Space)')
}
function transport(on){
 playing=on;inputHint()
 $('#play').innerHTML=icon(on?'pause':'play')
 playLabel(on)
 if(!on){all('.guideNote').forEach(x=>x.classList.remove('guideNote'));all('.lit').forEach(x=>x.classList.remove('lit'));all('.sounding').forEach(x=>x.classList.remove('sounding'));all('.tick').forEach(x=>x.style.display='none');release()}
}
$('#play').onclick=()=>run(!playing)
const loopTitle=v=>v?L('退出循环','Resume variation'):L('循环本句','Repeat the current phrase')
function setPin(v){
 pinned=v;modes();$('#loop').setAttribute('aria-pressed',String(v));$('#loop').title=loopTitle(v)
}
$('#loop').onclick=()=>{setPin(!pinned);send({type:'pin',on:pinned});notice(pinned?'Looping this phrase':'Variation resumed')}
function tempo(n){prefs.bpm=cfg.bpm=Math.max(44,Math.min(132,Math.round(n)));$('#tempo').value=cfg.bpm;timeline();update()}
$('#tempo').onchange=e=>tempo(+e.target.value||cfg.bpm)
$('#plus').onclick=()=>tempo(cfg.bpm+2)
$('#minus').onclick=()=>tempo(cfg.bpm-2)
$('#air').onchange=e=>{cfg.ambient=e.target.selectedIndex;summaries();update()}
$('#reverb').oninput=e=>{prefs.space=cfg.space=+e.target.value;fill(e.target);summaries();update()}
const colours={
 drone:[[53,'Khoomei'],[20,'Xun'],[35,'Bass Sheng'],[22,'Sheng'],[41,'Lusheng'],[39,'Matouqin'],[33,'Bass Rawap']],
 reed:[[52,'Kouxian'],[6,'Ruan'],[10,'Konghou'],[33,'Bass Rawap']],
 drum:[[27,'Dagu'],[42,'Tanggu'],[29,'Muyu']]
}
// Keep only deliberate overrides. An automatically selected seat or tempo
// must not accidentally pin the rest of the previous arrangement.
let prefs={},banks={},exampleMix=null
const soloList=[...voices[0],...voices[1],...voices[2]]
function bank(){
 const key=cfg.size===1?'solo':cfg.palette
 return banks[key]??={voices:{},vol:{},mute:{}}
}
function instrumentList(t,c=cfg){
 if(c.size===1&&t===0)return soloList
 const kind=River.bed(c,t)
 if(kind==='drone'&&c.palette===2)return colours.drone.filter(([id])=>id!==33)
 if(kind)return colours[kind]
 if(t===1)return [...voices[1],[18,'Xiao'],[2,'Dizi']]
 return voices[t]
}
function options(t){
 const list=instrumentList(t)
 const items=entries=>entries.map(([k,name])=>'<option value="'+k+'">'+L(instruments[k],name)+'</option>').join('')
 if(River.bed(cfg,t)){
  const choices=list
  if(River.bed(cfg,t)!=='drone')return items(choices)
  return [[L('人声','Voice'),[53]],[L('吹管','Winds'),[20,35,22,41]],[L('拉弦','Bowed'),[39]],[L('弹拨','Plucked'),[33]]].map(([group,ids])=>{
   const body=items(choices.filter(([k])=>ids.includes(k)))
   return body?'<optgroup label="'+group+'">'+body+'</optgroup>':''
  }).join('')
 }
 if(t!==3)return items(list)
 return [[L('吹管','Winds'),[22,26]],[L('弹拨','Plucked'),[6,10]],[L('击弦','Struck strings'),[11]],[L('打击','Percussion'),[12]]]
  .map(([family,ids])=>'<optgroup label="'+family+'">'+items(list.filter(([k])=>ids.includes(k)))+'</optgroup>').join('')
}
function recommendations(origin,palette,size){
 // The free melody starts from one neutral band in each style.
 const defaults=[
  {voices:[0,1,2,22],vol:[78,79,73,71],bpm:72,space:48},
  {voices:[4,53,18,12],vol:[72,70,62,58],bpm:58,space:74},
  {voices:[5,52,53,27],vol:[72,82,61,78],bpm:112,space:57}
 ]
 const layout=origin?River.preset(origin,palette,size):{
  palette:palette??0,size:size??4,first:0,weave:0,density:61,variation:35,ornament:46,...defaults[palette??0]}
 return {...layout,mute:[false,false,false,false],memory:67}
}
function rememberExample(){
 exampleMix={}
 for(const key of ['palette','size','voices','vol','mute','first','bpm','space','weave','density','variation','ornament','memory'])
  exampleMix[key]=structuredClone(cfg[key])
}
function syncControls(){
 $('#tempo').value=cfg.bpm;$('#air').selectedIndex=cfg.ambient;$('#reverb').value=cfg.space
 fill($('#reverb'));mixer();sliders();textureUI();summaries()
}
function applyDefaults(palette=prefs.palette){
 const rec=recommendations(cfg.origin,palette,prefs.size)
 // Legacy demos and recalled takes keep their own chairs until the
 // title changes. Resizing is independent of instrument selection.
 if(exampleMix&&exampleMix.palette===palette&&prefs.size!==1&&exampleMix.size!==1){
  Object.assign(rec,structuredClone(exampleMix))
  rec.size=prefs.size??rec.size
 }
 Object.assign(cfg,rec,prefs)
 const mix=bank()
 for(const key of ['voices','vol','mute'])Object.assign(cfg[key],mix[key])
 cfg.live=Math.min(mix.live??(cfg.palette?0:2),cfg.size-1)
 cfg.lead=cfg.first
 if(cfg.size===1)cfg.free=false
 syncControls()
}
function setEnsemble(key,value){
 if(cfg[key]===value)return
 prefs[key]=value
 const begin=cfg.song&&!ended?(plan?.serial??0):0
 release()
 applyDefaults(key==='size'?cfg.palette:value)
 restart(true,begin)
}
all('#seats button').forEach((button,i)=>button.onclick=()=>setEnsemble('size',i+1))
all('#palette button').forEach((button,i)=>button.onclick=()=>setEnsemble('palette',i))
function mixer(){
 all('#seats button').forEach((b,i)=>b.setAttribute('aria-pressed',i+1===cfg.size))
 all('#palette button').forEach((b,i)=>b.setAttribute('aria-pressed',i===cfg.palette))
 $('#mix').innerHTML=''
 $('#lead').innerHTML=''
 cfg.voices.forEach((v,t)=>{
  if(t>=cfg.size)return
  $('#lead').add(new Option(names(t,v),t))
  const row=document.createElement('div')
  row.className='channel'+(cfg.mute[t]?' off':'')
  row.style.setProperty('--col',colors[t])
  row.innerHTML='<svg viewBox="0 0 36 36" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round" stroke-linecap="round" fill="none"><path d="'+symbols[t]+'"/></svg><div class="choice row"><select aria-label="Instrument '+(t+1)+'">'+options(t)+'</select><i>'+icon('down')+'</i></div><div class="notes">'+'<i class="dot"></i>'.repeat(32)+'<div class="tick"></div></div><input type="range" min="0" max="100" value="'+cfg.vol[t]+'"><button></button>'
  const sel=row.querySelector('select'),vol=row.querySelector('input'),b=row.querySelector('button')
  sel.value=v
  function labels(){
   const name=names(t,cfg.voices[t])
   sel.setAttribute('aria-label',L('乐器 ','Instrument ')+(t+1))
   sel.title=name
   vol.setAttribute('aria-label',name+L('音量',' volume'))
   b.title=(cfg.mute[t]?L('取消静音 · ','Unmute '):L('静音 · ','Mute '))+name;b.setAttribute('aria-label',b.title)
   b.innerHTML=icon(cfg.mute[t]?'mute':'sound')
   b.setAttribute('aria-pressed',String(cfg.mute[t]))
   $('#lead').options[t].text=sel.selectedOptions[0].text
   const kind=River.bed(cfg,t)
   if(kind){
    const inst=cfg.voices[t]
    if(zh)sel.title=({39:'马头琴 · 换弓与泛音',41:'芦笙 · 五度随段落渐强渐弱',33:kind==='reed'?'低音热瓦普 · 切分拨弦':'低音热瓦普 · 疏拨留韵',53:'呼麦 · 持续低音与泛音',20:'埙 · 低音长吹，句间换气',35:'低音笙',22:'笙',52:'口弦 · 切分',6:'阮',10:'箜篌',27:'大鼓',42:'堂鼓',29:'木鱼'})[inst]
    const art=inst===39?symbols[1]:inst===33?symbols[0]:inst===20?'M18 3C11 3 6 16 6 23C6 35 30 35 30 23C30 16 25 3 18 3ZM15 5Q18 7 21 5M13 16h1m8 0h1M11 22h1m12 0h1M17 27h2':inst===53?'M2 18H6L9 11L13 26L17 4L21 32L25 13L29 22L32 18H35':kind==='drum'?'M5 11Q18 4 31 11V27Q18 34 5 27ZM5 11Q18 18 31 11M5 12L12 29L18 15L24 29L31 12':kind==='drone'?symbols[3]:inst===52?'M33 13L18 12A10 10 0 1 0 18 24L33 23M34 18H10L7 15':symbols[0]
    row.querySelector('svg path').setAttribute('d',art)
   }else if(t===0&&cfg.size===1){
    const family=voices.findIndex(list=>list.some(([k])=>k===cfg.voices[t]))
    row.querySelector('svg path').setAttribute('d',symbols[family]??symbols[0])
   }else if(t===1){
    row.querySelector('svg path').setAttribute('d',symbols[[2,18].includes(cfg.voices[t])?2:1])
   }else if(t===3){
    if(zh)sel.title=({22:'笙 · 托腔',26:'巴乌 · 接腔',10:'箜篌 · 点拨',6:'阮 · 点拨',11:'扬琴 · 击弦',12:'编钟 · 段落点染'})[cfg.voices[t]]
    row.querySelector('svg path').setAttribute('d',cfg.voices[t]===12?'M5 26H31L28 21V13Q18 1 8 13V21ZM15 29Q18 35 21 29M18 7V3':symbols[[6,10,11].includes(cfg.voices[t])?0:cfg.voices[t]===26?2:3])
   }
  }
  sel.refreshLabels=labels;labels();fill(vol)
  sel.onchange=()=>{
   release();bank().voices[t]=cfg.voices[t]=+sel.value;labels();summaries()
   update();inputHint();cue()
  }
  vol.oninput=()=>{bank().vol[t]=cfg.vol[t]=+vol.value;fill(vol);update()}
  b.onclick=()=>{bank().mute[t]=cfg.mute[t]=!cfg.mute[t];row.classList.toggle('off',cfg.mute[t]);labels();update()}
  $('#mix').append(row)
 })
 $('#lead').value=cfg.live
}
$('#lead').onchange=e=>{release();bank().live=cfg.live=+e.target.value;e.target.blur();update();inputHint()}
$('#jump').onclick=()=>{
 $('.keys').open=true
 $('.keys').scrollIntoView({block:'center',behavior:matchMedia('(prefers-reduced-motion: reduce)').matches?'instant':'smooth'})
 $('#keyboard button').focus({preventScroll:true})
}
function arc(){
 $('#arc').innerHTML=['Opening','Flow','Turn','Return'].map((name,i)=>'<span>'+L('<i>'+'起承转合'[i]+'</i>',name)+'</span>').join('<b></b>')
}
function summaries(){
 const solo=cfg.size===1
 $('#spaceValue').textContent=(cfg.ambient?$('#air').options[cfg.ambient].text:L('环境声已关闭','Ambience off'))+L(' · 混响 ',' · Reverb ')+cfg.space+'%'
 $('#density').closest('label').hidden=solo
 $('#density').disabled=solo
 $('#density').closest('label').title=solo?L('独奏时不生成伴奏','No accompaniment in Solo'):''
 $('#weave').hidden=solo
}
function sliders(){
 params.forEach((key,i)=>{
  const input=$('#'+key)
  input.title=detail(i)
  function adjust(v,post){
   cfg[key]=v;input.value=v;fill(input)
   input.nextElementSibling.value=v+'%'
   if(!post)return
   if(pinned&&['variation','density'].includes(key)){setPin(false);send({type:'pin',on:false})}
   summaries();update()
  }
  input.oninput=()=>adjust(prefs[key]=+input.value,true)
  input.ondblclick=()=>{delete prefs[key];adjust(recommendations(cfg.origin,cfg.palette,cfg.size)[key],true)}
  adjust(cfg[key],false)
 })
}
function loadArrangement(origin=0,demo=null,saved=null){
 // Ambience belongs to the listening session, including during recall.
 const ambient=cfg?.ambient??0
 release()
 prefs={};banks={};exampleMix=null
 stopSample()
 at=0;ended=false;position=-1
 const seed=saved?.seed??newSeed()
 cfg=saved?structuredClone(saved):{...defaults(origin,seed),song:cfg?.song??true}
 cfg.ambient=ambient
 if(saved){
  rememberExample()
  syncControls()
 }else{
  applyDefaults()
  // Keep the original demonstration links and their instrument lineups.
  if(demo&&demo[1]){
   const [,palette,size,bass]=demo
   Object.assign(cfg,recommendations(0,palette,size),{lead:0,live:0,
    weave:River.preset(origin).weave})
   if(bass!=null)cfg.voices[1]=bass
   rememberExample()
   syncControls()
  }
 }
 borrowUI()
 answer=null;showTheme(null)
 setPin(false);versionUI();elapsed=0
 if(node)send({type:'init',cfg,run:playing,at,score:scoreFor(cfg)})
 else preview()
}
$('#shuffle').onclick=()=>regenerate(newSeed())
function regenerate(seed){
 checkpoint()
 release()
 cfg.seed=seed
 cfg.offset=opening(seed)
 const keep=!!theme&&$('#keep').checked
 // Recompose with the current title, player identities and mix.
 restart(keep)
 notice(titleOf(cfg.origin)+' · '+(keep?L('已保留跟弹乐句','Your phrase was kept'):playing?L('再演绎','New arrangement'):L('按播放试听','Ready to play')))
}
$('#reset').onclick=()=>{
 restoreRecommended(cfg.origin)
 restart(true,cfg.song&&!ended?(plan?.serial??0):0)
 notice(titleOf(cfg.origin)+L(' · 已恢复推荐',' · Defaults restored'))
}
const keys='asdfghjkl;'
async function press(i){
 stopSample()
 if(i===currentKey)return
 if(cfg.mute[cfg.live]||!cfg.vol[cfg.live]){notice(L('请调高音量或取消静音','Raise or unmute this part'));return}
 release();currentKey=i
 all('#keyboard button')[i].classList.add('down')
 all('#digits button').forEach(x=>x.classList.toggle('pressed',+x.dataset.i===i))
 const id=++token
 try{if(!node||ctx.state!=='running')await ready();if(id===token)send({type:'press',track:cfg.live,k:scale[i]})}catch{notice('Open this file in a browser with Web Audio.')}
}
function release(i=currentKey){
 if(i===undefined||i!==currentKey)return
 token++;all('#keyboard button')[i].classList.remove('down')
 all('#digits .pressed').forEach(x=>x.classList.remove('pressed'))
 send({type:'lift',k:scale[i]});currentKey=undefined
}
scale.forEach((k,i)=>{
 const b=document.createElement('button')
 bindNote(b,i)
 $('#keyboard').append(b)
})
window.addEventListener('blur',()=>release())
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.repeat||$('#dialog').open||e.target.matches('input:not([type=range]),select')||e.target.closest('.popup'))return
 if(e.code==='Space'&&e.target.closest('button,summary'))return
 if(e.code==='Space'){e.preventDefault();run(!playing)}
 const i=keys.indexOf(e.key.toLowerCase());if(i>=0)press(i)
}
window.onkeyup=e=>release(keys.indexOf(e.key.toLowerCase()))
function modal(title,body){$('#modalTitle').textContent=title;$('#content').innerHTML=body;if(!$('#dialog').open)$('#dialog').showModal()}
$('#close').onclick=()=>$('#dialog').close()
$('#dialog').onclick=e=>{const b=$('#dialog').getBoundingClientRect();if(e.target===$('#dialog')&&(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom))$('#dialog').close()}
all('select').forEach(s=>s.addEventListener('change',()=>s.blur()))
$('#guide').onclick=()=>modal(L('演奏指南','Playing guide'),zh?
 '<p><b>选曲</b>　每首古曲带有推荐乐器、速度、合奏方式和技法。换曲时载入新曲目的全部推荐设置，之后可自由调整。重选当前曲名会保留调整并从头播放。点「恢复推荐」可重新采用当前曲目的默认值。</p><p><b>环境声</b>　每次打开页面时默认关闭。在「空间」里选择环境声，换曲、恢复推荐和播放收藏都会保留你的选择。下载音频时沿用当前环境声。</p>'+
 '<p><b>再演绎</b>　保留曲名与混音，为同一首曲写出新版本。点击其他曲名换曲。自己的跟弹乐句可在下方单独选择保留。</p>'+
 '<p><b>独奏</b>　固定一件乐器演奏整曲。合奏时把密度降到零仍可听到不同主奏轮换。弦歌让各声部对话，长吟让低音持续或换气，击节采用稳定拍点。在「表现」里调节变化和技法，在乐器下方选择合奏方式。自动模式的绿点显示当前织体。</p>'+
 '<p><b>整曲</b> 有五段，点击段落名可以跳转。漫游会一直生成。点「循环本句」重复伴奏，仍可跟弹和应答。点母题旁的播放键可试听原型，听完接着播放。</p><p><b>版本</b>　点击种子可输入编号或复制链接。相同种子配合相同设置可重现同一版。上一版可找回最近十版。收藏将整曲或漫游起点保存在当前浏览器，点右侧箭头查看。整曲可从更多菜单下载 MP3，不含跟弹和回复。</p><p><b>跟弹</b>　播放中连弹两个音再停一拍，乐队就会回应。也可用 A S D F G H J K L 和分号键。自由弹奏时乐器只留给你。</p><p>双击滑杆恢复推荐值。技法调到 0% 可关闭主奏装饰，记忆控制乐队记住跟弹乐句的时间。</p>':
 '<p>Choosing a different title loads its full recommended setup. Adjust it as you like and press <b>Play</b> or Space. Pause and Play resume the piece. <b>Regenerate</b> keeps the title, instruments, speed and mix. It releases Loop and Lock backing. <b>Reset</b> restores the recommended setup for the selected title.</p><p><b>Ambience</b> starts off each time you open the page. Choose a sound in <b>Space</b>. It stays selected across titles, resets and capture playback. Audio downloads include the current ambience.</p>'+
 '<p><b>Piece</b> develops a theme in five sections. Jump using the chapter names. Download a full MP3 from More, excluding live input and replies. Tap the play button by Theme to audition the original, then resume. <b>Flow</b> plays continuously. Choose one to four parts. Cantabile lets the players trade the melody, Drone sustains a low voice, Pulse adds shifting accents and a drum in the fourth seat.</p>'+
 '<p><b>Expression</b> controls density, variation and ornament. Choose how the parts interact below the instruments. Double-click an expression slider to reset it. Dark bars show the lead. Light bars show support. A dot marks the featured technique. Loop a phrase and lower Ornament to 0% to compare. Adjust reverb in Space.</p>'+
 params.map((k,i)=>'<div class="row"><strong>'+k+'</strong><span>'+desc[i]+'</span></div>').join('')+
 '<p><b>Play along</b> opens the keyboard. In Answer, play at least two notes while playing, even during a loop. Pause for a beat to hear an answer. You can also type A S D F G H J K L and semicolon. Choose Keep my phrase before regenerating to keep your notes. Forget clears them. Free play reserves the live instrument for you. In Solo this leaves the entire part to you.</p>'+
 '<p><b>Loop phrase</b> repeats the backing while you play and receive replies. Save stores a piece or a Flow starting point in this browser. The arrow opens Favorites. Previous version steps back through ten versions. Click the seed to enter a code or share the current settings.</p>')
$('#credits').onclick=()=>modal(L('流觞 · 许可','Liushang · Licenses'),
 '<p>Liushang and SiZhu engine · AGPL-3.0-only<br>Felucca · GPL-3.0-only<br>Felucca Engines · MIT<br><a href="https://lame.sourceforge.net/" target="_blank" rel="noopener">LAME</a> / lamejs 1.2.1 · LGPL v3<br>Inter Tight / Ma Shan Zheng · SIL OFL 1.1</p>'+
 '<p>'+L('本程序不提供任何担保。','This program comes without any warranty.')+'</p>'+
 '<p><a href="Liushang-source.zip" download>'+L('下载对应源码与许可','Download corresponding source and licenses')+'</a></p>')
VERSIONSHERE
AUDIOHERE
addEventListener('hashchange',openExample)
translate();openExample();fill($('#gain'))
