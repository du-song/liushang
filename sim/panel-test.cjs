// SPDX-License-Identifier: AGPL-3.0-only
const assert=require('node:assert/strict'),fs=require('fs'),vm=require('vm')
const html=fs.readFileSync(process.argv[2]||'Liushang-FM1.html','utf8')
const [sound,script]=Array.from(html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g),m=>m[1])
const storage=new Map()
async function panel(location={protocol:'file:'}){
 const els=[],ids=new Map(),listeners={}
 let processor
 function el(){
  const cls=new Set()
  const e={dataset:{},style:{setProperty(){}},getAttribute(k){return this[k]},setAttribute(k,v){this[k]=v},removeAttribute(k){delete this[k]},append(){},addEventListener(){},querySelector:el,
   classList:{add:s=>cls.add(s),contains:s=>cls.has(s),toggle(s,on){if(on)cls.add(s);else cls.delete(s)}},
   getContext(){return {createImageData:()=>({data:new Uint8Array(240*240*4)}),putImageData(){}}}}
  els.push(e);return e
 }
 function query(k){
  const actual=els.find(e=>e.id&&'#'+e.id===k)
  if(actual)return actual
  if(!ids.has(k))ids.set(k,el())
  return ids.get(k)
 }
 query('#audio').textContent=sound
 const doc={querySelector:query,querySelectorAll:k=>els.filter(e=>'.'+e.className?.split(' ')[0]===k),createElement:el,addEventListener:(k,v)=>listeners[k]=v}
 const ctx=vm.createContext({location,crypto,atob,WebAssembly,console,document:doc,window:{addEventListener(){}},matchMedia:()=>({matches:false}),TextDecoder,
  localStorage:{removeItem:k=>storage.delete(k),getItem:k=>storage.get(k)||null,setItem:(k,v)=>storage.set(k,v)},
  AudioContext:class{sampleRate=44100;async resume(){}createScriptProcessor(){processor={connect(){}};return processor}}
 })
 vm.runInContext(sound+'\n'+script+'\n;globalThis.st=()=>state',ctx)
 const block=(count=1)=>{while(count--)processor.onaudioprocess({outputBuffer:{getChannelData:()=>new Float32Array(1024)}})}
 async function key(k,down){
  listeners[down?'keydown':'keyup']({key:k,code:k==='['?'BracketLeft':/^\d$/.test(k)?'Digit'+k:k.length===1?'Key'+k.toUpperCase():k,preventDefault(){}})
  await new Promise(resolve=>setImmediate(resolve))
  block()
 }
 const tap=async k=>{await key(k,true);await key(k,false)}
 return {key,tap,block,query,st:ctx.st,lit:k=>query('#p'+k).classList.contains('lit')}
}
;(async()=>{
 for(const hostname of ['liushang-folio.swivel-5279.chatgpt.site','sizhu.org']){
  const preview=await panel({protocol:'https:',hostname})
  await preview.tap('4')
  assert(preview.query('#share').href.startsWith(hostname==='sizhu.org'?'https://sizhu.org/l?t=':'./l.html#'))
 }
 const keyboard=await panel()
 const initial=keyboard.st()[20]
 assert.equal(keyboard.query('html').lang,'zh-Hans')
 await keyboard.key('Escape',true)
 keyboard.block(36)
 assert.equal(keyboard.st()[9],0)
 assert.equal(keyboard.st()[20],initial|512)
 assert.equal(keyboard.query('html').lang,'en')
 assert.equal(keyboard.query('#guideEn').hidden,false)
 assert.equal(keyboard.query('#guideZh').hidden,true)
 assert.equal(keyboard.query('#hint').textContent,'Press PLAY or Space to begin')
 await keyboard.key('Escape',false)
 assert.equal(keyboard.st()[9],0)
 const restored=await panel()
 assert.equal(restored.query('html').lang,'en')
 await restored.tap('Escape');assert.equal(restored.st()[9],4)
 await restored.tap('Escape');assert.equal(restored.st()[9],5)
 await restored.key('Escape',true);restored.block(42);await restored.key('Escape',false)
 assert.equal(restored.st()[9],5);assert.equal(restored.st()[20],initial)
 assert.equal(restored.query('html').lang,'zh-Hans')
 assert.equal(restored.query('#guideEn').hidden,true)
 assert.equal(restored.query('#guideZh').hidden,false)
 console.log('Bundled FM-1 panel: hold Esc, both languages, reload and short Esc OK')
 const full=await panel()
 for(const [i,k] of [...'asdfghjklzxcvbnm'].entries()){
  await full.key(k,true)
  assert(full.lit([0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26][i]),k)
  assert.equal(full.st()[9],0)
  await full.key(k,false)
 }
 const a=await panel()
 for(const [k,midi,i] of [['a',38,0],['h',50,9],['s',40,2],['j',52,11]]){
  await a.key(k,true)
  assert.equal(a.st()[22],midi)
  for(const w of [0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26])assert.equal(a.lit(w),i===w)
  await a.key(k,false)
  assert.equal(a.st()[22],0)
 }
 await a.tap('4')
 assert.equal(a.st()[9],6);assert.match(a.query('#share').href,/^\.\/l\.html#[A-Za-z0-9_-]{32}$/)
 await a.tap('4');assert.equal(a.st()[9],0);assert(a.query('#share').hidden)
 const seed=a.st()[4]
 await a.tap('3');assert.equal(a.st()[9],2)
 await a.tap('3');assert.equal(a.st()[11],1)
 await a.tap('5');assert.notEqual(seed,a.st()[4])
 const b=await panel();assert.equal(b.st()[11],1)
 await b.tap('3');await b.tap('ArrowLeft')
 await b.key('3',true);b.block(32);await b.key('3',false);assert.equal(b.st()[4],seed)
 await b.key('[',true);assert(b.st()[22]);b.block(140);assert(b.st()[22]&&b.st()[23]);await b.key('[',false);b.block(22);assert(!b.st()[22])
 const book='liushang.fm1.book.v2',start='liushang.fm1.start.v1'
 const hold=async n=>{await b.key('5',true);b.block(n);await b.key('5',false)}
 await b.tap('3')
 assert.equal(b.st()[9],2)
 await hold(95) // no preceding tap
 await b.tap('5');await hold(60) // released early
 for(const k of ['3','ArrowRight','a',' ']){
  await b.tap('5');await b.tap(k)
  assert.equal(b.st()[9],2);assert.equal(b.st()[11],1);assert(!(b.st()[0]&1024))
  await hold(95)
 }
 await b.tap('5');b.block(440);await hold(95) // expired
 assert.equal(b.st()[11],1);assert(storage.has(book)&&storage.has(start))
 storage.set('unrelated','keep')
 await b.tap('5');await b.key('5',true);b.block(83);assert.equal(b.st()[11],1)
 b.block(10);await b.key('5',false);b.block(12)
 assert.equal(b.st()[9],0);assert.equal(b.st()[11],0);assert.equal(b.st()[4],seed)
 assert(!storage.has(book)&&!storage.has(start));assert.equal(storage.get('unrelated'),'keep')
 const fresh=await panel();assert.equal(fresh.st()[11],0)
 await fresh.tap(' ');await fresh.tap('3');await fresh.tap('5')
 await fresh.key('5',true);fresh.block(95);await fresh.key('5',false)
 assert.equal(fresh.st()[9],2);assert(fresh.st()[0]&1024)
 await fresh.tap(' ');await fresh.tap('3')
 assert.equal((await panel()).st()[11],1)
 console.log('Panel reset: single hold, cancel, timeout, playing guard, clear, restart and re-save OK')
 console.log('Bundled simulator key events, A/H + S/J lamps and sound, 3 save, refresh, arrows and hold to load, [ brush OK')
 // Two actual LS09 slots from 7a8a2f5, with Roam on and off.
 const legacy='liushang.fm1.book.v1',current='liushang.fm1.book.v2'
 const old=[1,2,0,123,0,0,0,0,72,152,25,27,13,5,82,167,209,23,0,1,2,11,
            1,2,0,158,251,162,72,0,72,24,25,27,13,5,82,167,209,23,0,1,2,11,
            ...Array(132).fill(0),3,0,0,0]
 storage.clear()
 storage.set(legacy,JSON.stringify(old))
 storage.set('liushang.fm1.start.v1',JSON.stringify([0x4c530180,456]))
 const upgrade=await panel()
 assert.equal(upgrade.st()[11],2)
 assert.equal(upgrade.st()[20],0x4c530180)
 await upgrade.tap('3');await upgrade.tap('3')
 assert.equal(storage.get(legacy),JSON.stringify(old))
 const canonical=old.slice(0,44);canonical[9]&=127
 assert.deepEqual(JSON.parse(storage.get(current)).slice(0,44),canonical)
 assert.equal((await panel()).st()[11],3)
 // Failed imports must never be replaced by an empty or partial collection.
 for(const key of [legacy,current])for(const raw of ['{','null','[1]',JSON.stringify(old.with(23,1)),JSON.stringify(old.with(8,0))]){
  storage.clear();storage.set(key,raw)
  const broken=await panel()
  assert.equal(broken.st()[11],0)
  await broken.tap('3');await broken.tap('3')
  assert.equal(storage.get(key),raw)
  if(key===legacy)assert(!storage.has(current))
  assert.match(broken.query('#hint').textContent,/仅本次/)
  if(raw==='[1]'){
   await broken.tap('3');await broken.tap('5');await broken.key('5',true)
   broken.block(95);await broken.key('5',false)
   assert(!storage.has(current)&&!storage.has(legacy))
   await broken.tap('3');await broken.tap('3')
   assert.equal((await panel()).st()[11],1)
  }
 }
 console.log('Legacy favorites, playback preference, save and reload, unreadable book protection OK')
})().catch(e=>{console.error(e.message,e.stack.split('\n').filter(l=>l.length<180).slice(-6));process.exit(1)})
