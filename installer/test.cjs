// SPDX-License-Identifier: AGPL-3.0-only
// Run the actual bundled page against a local Web MIDI double. No USB access.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm')
const page=fs.readFileSync('dist/Liushang-Install.html','utf8')
const guide=page.split('id="guide"')[1].split('</main>')[0]
for(const key of ['PLAY','MASTER','PRESETS','SELECT','REC','EDIT','ARP','SEQ','HOME','ALGORITHM',
                  'ENV','K1–K4','GLO','LFO','SCL','FX','OCT','白键','黑键 1–5','黑键 6–11','SAVE'])
 assert(guide.includes('>'+key),key+' missing from panel guide')
assert(guide.includes('二维码')&&guide.includes('主题漫游、下一主题、单曲循环')&&!guide.includes('播完即停'))
assert(guide.includes('弦歌、长吟、击节')&&page.includes('切回丝竹 SZ53'))
assert.match(guide,/EDIT.+调音量.+换乐器/)
assert.match(guide,/REC.+长按回上一版/)
assert.match(guide,/GLO.+守意、疏密、变化、技法/)
assert.match(guide,/HOME.+全画.+速查.+长按切换中英文/)
assert(guide.includes('拂弦')&&guide.includes('静音')&&guide.includes('恢复合奏'))
const firmware=fs.readFileSync('dist/liushang-ls09.fwsc')
const ls='FM-1_76830009', sz='FM-1_89640053', loader='ota-FM-1_900'
function rig(identity=sz,after=ls,languages=['zh-CN'],storage){
 const items={},el=id=>items[id]??={click(){this.clicked=true},setAttribute(k,v){this[k]=v}}
 const input={name:'Felucca',state:'connected',async open(){}},output={...input}
 const midi={inputs:new Map([[1,input]]),outputs:new Map([[2,output]])}
 const labels=[...page.matchAll(/data-en="([^"]*)">([^<]+)</g)].map(m=>({dataset:{en:m[1]},textContent:m[2]}))
 const doc={documentElement:{},getElementById:el,querySelector:el,createElement:el,querySelectorAll:()=>labels}
 const errors=[]
 const context=vm.createContext({console,crypto,TextEncoder,Blob,URL,atob,btoa,document:doc,
   navigator:{languages,requestMIDIAccess:async()=>midi},window:{isSecureContext:true,addEventListener(){}},localStorage:storage,clearTimeout,
   setTimeout:(f,ms)=>setTimeout(f,ms===30000?1:Math.min(5,ms))})
 vm.runInContext(page.match(/<script>([\s\S]+)<\/script>/)[1]+
   '\nObject.assign(globalThis,{lsBytes,pack7,unpack7,bkCrc,bkU32,bkPack,logicalImage,readBackup})',context)
 assert.deepEqual(Buffer.from(context.lsBytes),firmware)
 const bundled=context.logicalImage(firmware)
 let image=bundled
 const send=bytes=>input.onmidimessage({data:Uint8Array.from([240,...bytes,247])})
 const reply=body=>send(context.pack7([...body,~body.slice(6).reduce((a,b)=>a+b,0)&255]))
 const backupData=[Uint8Array.from([22,110,214]),Uint8Array.from([11,42,167])]
 let waiting=null,queue=[],upgrades=0,reads=0
 function ask(){
   waiting=queue.shift()
   const [off,n]=waiting
   reply([0,89,48,8,0,0,0,off&255,off>>8&255,off>>16&255,off>>>24,n&255,n>>8,0])
 }
 output.send=msg=>{
  try{
   if(msg[1]===125){
     const [cmd,id]=msg.slice(4)
     if(cmd===1)send([125,70,76,1,...Buffer.from('SiZhu SZ53\0')])
     else if(cmd===65){
       const ids=[0,1,2,3,4,5,6,7,8,9,32,33,34]
       send([125,70,76,65,1,0,13,...ids.flatMap(i=>{
         const b=backupData[i]||[]
         return [i,...context.bkU32(b.length),...context.bkU32(context.bkCrc(b))]
       })])
     }else if(cmd===66){
       const b=backupData[id]
       send([125,70,76,66,id,0,0,0,0,0,0,b.length,0,...context.bkPack(b)])
     }else throw Error('Unexpected editor command')
   }else if(msg[1]===34&&msg[4]===127){
     assert.equal(el('upgradeMark').hidden,image!==bundled)
     upgrades++
     queue=identity===loader?[[0,512],[1024,512],[image.length-512,512],[0xf0000000,8]]:
                              [[0,64],[64,160],[0xe0000000,8]]
     ask()
   }else{
     const p=context.unpack7(msg.slice(1,-1))
     if(p[2]===17){
       const text=p[3]||identity===loader?identity:identity.slice(0,8)
       reply([0,89,17,27,0,0,...Buffer.from(text.padEnd(27,'\0'))])
     }else{
       const [address,n]=waiting
       const a=Buffer.from(p.slice(14,-1))
       assert.equal(Buffer.from(p).readUInt32LE(7),address)
       if(address>=0xe0000000){
         assert.equal(a.toString(),'success\0')
         identity=identity===loader?after:loader
       }else{
         assert.deepEqual(a,Buffer.from(image.slice(address,address+n)))
         reads++;ask()
       }
     }
   }
  }catch(e){errors.push(e);throw e}
 }
 const choose=async file=>{
    el('file').files=[{size:file.length,arrayBuffer:()=>Uint8Array.from(file).buffer}]
    await el('file').onchange()
    if(/官方 SZ53 文件校验通过|SZ53 verified/.test(el('state').textContent))image=context.logicalImage(file)
 }
 const go=async()=>{await el('go').onclick();if(errors.length)throw errors[0]}
 const confirm=async()=>{el('ack').checked=true;el('ack').onchange();await go()}
 return {go,confirm,choose,el,context,midi,input,output,labels,get upgrades(){return upgrades},get reads(){return reads}}
}
async function main(){
 const storage={value:null,getItem(){return this.value},setItem(k,v){this.value=v},removeItem(){this.value=null}}
 const en=rig(sz,ls,['fr','en-GB','zh-Hant'],storage)
 assert.equal(en.context.document.documentElement.lang,'en')
 assert(en.labels.some(x=>x.textContent==='Quick guide'))
 assert(en.labels.length>=34&&en.labels.every(x=>!/[一-鿿]/.test(x.textContent)))
 assert.equal(en.el('go').textContent,'Connect FM-1')
 await en.go()
 assert.equal(en.el('go').textContent,'Download backup')
 en.el('lang').onclick()
 assert.equal(en.el('go').textContent,'备份到本机')
 assert.equal(storage.value,'zh')
 assert.equal(rig(sz,ls,['en'],storage).el('go').textContent,'连接 FM-1')
 await en.go()
 en.el('lang').onclick()
 assert.equal(en.el('go').textContent,'Install Liushang LS09')
 assert.match(en.el('note').textContent,/backup downloaded/)
 assert.equal(en.upgrades,0);assert(en.el('go').disabled)
 await en.confirm()
 assert.equal(en.upgrades,2)
 assert.match(en.el('state').textContent,/verified FM-1_76830009/)
 const auto=rig(ls,ls,['zh-Hant-HK','en'])
 await auto.go();auto.el('lang').onclick()
 assert.equal(auto.el('go').textContent,'Reinstall Liushang LS09')
 assert.match(auto.el('note').textContent,/saved takes/)
 assert.equal(auto.upgrades,0)
 const invalid=rig(ls,sz,['ja'])
 await invalid.choose(Buffer.alloc(12));assert.match(invalid.el('state').textContent,/Select the official/)
 if(process.env.SZ53_PACKAGE){
   await invalid.choose(fs.readFileSync(process.env.SZ53_PACKAGE));await invalid.go()
   assert.equal(invalid.el('go').textContent,'Install SiZhu SZ53')
   assert.equal(invalid.upgrades,0)
 }
 console.log('Installer: locale order, storage, live language change, backup, confirmation and readback OK')
 const d=rig()
 await d.go()
 assert.match(d.el('go').textContent,/备份/)
 await d.go()
 assert.ok(d.el('a').clicked)
 assert.ok(d.el('go').disabled)
 assert.equal(d.upgrades,0)
 await d.confirm()
 assert.equal(d.upgrades,2)
 assert.equal(d.reads,5)
 assert.match(d.el('state').textContent,/已回读 FM-1_76830009/)
 for(const version of ['FM-1_76830001','FM-1_76830002','FM-1_76830003','FM-1_76830004','FM-1_76830005','FM-1_76830006','FM-1_76830007','FM-1_76830008']){
  const prior=rig(version)
  await prior.go()
  assert.equal(prior.upgrades,0)
  assert.match(prior.el('note').textContent,/收藏/)
  assert.ok(prior.el('go').disabled)
  await prior.confirm()
  assert.equal(prior.upgrades,2)
  assert.match(prior.el('state').textContent,/已回读 FM-1_76830009/)
 }
 const badReturn=rig(ls)
 await badReturn.choose(Buffer.alloc(15))
 assert.match(badReturn.el('state').textContent,/请选择官方发布/)
 await badReturn.choose(Buffer.alloc(612216))
 assert.match(badReturn.el('state').textContent,/校验失败/)
 if(process.env.SZ53_PACKAGE){
   const back=rig(ls,sz)
   await back.choose(fs.readFileSync(process.env.SZ53_PACKAGE))
   assert.match(back.el('state').textContent,/官方 SZ53 文件校验通过/)
   await back.go();await back.confirm()
   assert.equal(back.upgrades,2)
   assert.match(back.el('state').textContent,/已回读 FM-1_89640053/)
   console.log('Verified optional SZ53 return path')
 }
 const resume=rig(loader);await resume.go();await resume.confirm()
 assert.equal(resume.upgrades,1)
 assert.match(resume.el('state').textContent,/已回读/)
 const wrong=rig('XY-1_015');await wrong.go();assert.match(wrong.el('state').textContent,/未找到/)
 const many=rig();many.midi.inputs.set(3,{...many.input});await many.go()
 assert.match(many.el('state').textContent,/多个/)
 const broken=rig();broken.context.lsBytes[500]^=1;await broken.go()
 assert.match(broken.el('state').textContent,/校验失败/)
 const dropped=rig();await dropped.go();await dropped.go();dropped.input.state='disconnected'
 dropped.midi.onstatechange();assert.match(dropped.el('state').textContent,/断开/)
 const mismatch=rig(loader,sz);await mismatch.go();await mismatch.confirm()
 assert.match(mismatch.el('state').textContent,/与目标不符/)
 const same=rig(ls);await same.go()
 assert.match(same.el('state').textContent,/同版本/)
 assert.match(same.el('go').textContent,/重新安装流觞 LS09/)
 assert(same.el('go').disabled&&!same.el('ack').checked&&!same.upgrades)
 await same.confirm()
 assert.equal(same.upgrades,2);assert.equal(same.reads,5)
 assert.match(same.el('state').textContent,/已回读 FM-1_76830009/)
 const unchecked=rig(ls);await unchecked.go();await unchecked.go()
 assert.match(unchecked.el('state').textContent,/核对备份/)
 if(process.env.SZ53_PACKAGE){
   const current=rig(sz,sz)
   await current.choose(fs.readFileSync(process.env.SZ53_PACKAGE))
   await current.go();assert.match(current.el('state').textContent,/当前已安装/)
   assert.equal(current.upgrades,0)
 }
 const switched=rig();await switched.go();await switched.go()
 switched.midi.outputs.set(2,{...switched.output});await switched.confirm()
 assert.match(switched.el('state').textContent,/设备已更换/)
 for(const test of [wrong,many,broken,dropped,unchecked,switched])assert.equal(test.upgrades,0)
 console.log('Installer: full backup, staged transfer, resume, readback and refusal cases OK')
}
main().catch(e=>{console.error(e);process.exitCode=1})
