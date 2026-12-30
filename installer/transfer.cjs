// SPDX-License-Identifier: AGPL-3.0-only
// Bridge the packaged client and unmodified target C update cores via stdio.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm')
const {spawn}=require('node:child_process'),{once}=require('node:events')
const page=fs.readFileSync('dist/Liushang-Install.html','utf8')
const context=vm.createContext({atob,setTimeout,clearTimeout,TextEncoder})
vm.runInContext(page.match(/<script>([\s\S]+)<\/script>/)[1].split('// SPDX-License-Identifier: AGPL-3.0-only')[0]+
  '\nObject.assign(globalThis,{Updater,image:logicalImage(lsBytes)})',context)
async function test(){
  const core=spawn('.build/flash-test',[],{stdio:['pipe','pipe','inherit']})
  const finished=once(core,'exit')
  const timer=setTimeout(()=>core.kill(),90000)
  const replies=core.stdout[Symbol.asyncIterator]()
  const link={
    async read(){
      const {done,value}=await replies.next()
      assert(!done,'Unexpected end of stream')
      assert.equal(value[0],240)
      assert.equal(value.at(-1),247)
      return value
    },
    send(packet){return core.stdin.write(Buffer.from(packet))}
  }
  try{
    const updater=new context.Updater(null)
    for(const finish of [0xe0000000,0xf0000000]){
      const result=await updater.serve(link,context.image,finish,8000)
      assert(result.finished)
    }
    assert.equal((await finished)[0],0)
  }finally{clearTimeout(timer);core.stdin.end()}
}
test().catch(e=>{console.error(e);process.exitCode=1})
