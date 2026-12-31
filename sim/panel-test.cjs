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
  localStorage:{getItem:k=>storage.get(k)||null,setItem:(k,v)=>storage.set(k,v)},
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
 console.log('Bundled simulator key events, A/H + S/J lamps and sound, 3 save, refresh, arrows and hold to load, [ brush OK')
})().catch(e=>{console.error(e.message,e.stack.split('\n').filter(l=>l.length<180).slice(-6));process.exit(1)})
