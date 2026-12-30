// SPDX-License-Identifier: AGPL-3.0-only
const $=id=>document.getElementById(id)
const lsTarget={title:'流觞 LS09',product:'FM-1_76830009',hash:lsHash,bytes:lsBytes}
const szTarget={title:'丝竹 SZ53',product:'FM-1_89640053',
  hash:'955fab53c96aebdb68875cd58f10104a0ad4841653a897a33f4057135e43b68f'}
let target=lsTarget, stage='connect', device, access, busy=false, writing=false
const check=(ok,message)=>{if(!ok)throw Error(message)}
function say(text,fraction,error=false){
  $('state').textContent=text
  $('state').className=error?'bad':''
  $('bar').hidden=fraction==null
  if(fraction!=null)$('bar').value=fraction
}
function paint(){
  $('install').textContent='安装'+target.title
  const confirm=stage==='confirm'
  $('safety').hidden=!confirm
  $('go').textContent=busy?'正在处理…':stage==='backup'?'备份到本机':
    confirm?(device.loader?'继续写入':device.identity===target.product?'重新安装':'安装')+target.title:'连接 FM-1'
  $('go').disabled=busy||(confirm&&!$('ack').checked)
  $('again').hidden=busy||stage==='connect'
  $('file').disabled=busy
  $('reset').hidden=busy||target===lsTarget
}
function reset(){
  device=null
  stage='connect'
  $('ack').checked=false
  paint()
}
function ready(note){
  $('note').textContent=note
  $('ack').checked=false
  stage='confirm'
}
function onePair(midi){
  const names=/fm-1|felucca|^ota[- ]|composite|sinco|usb-midi/i
  const ports=group=>[...group.values()].filter(p=>p.state!=='disconnected'&&names.test(p.name))
  check(ports(midi.inputs).length<=1 && ports(midi.outputs).length<=1,
    '发现多个可能的 MIDI 端口。请仅连接一台 FM-1。')
}
class SingleUpdater extends Updater{
  async find(filter){
    onePair(this.access)
    const found=await super.find(id=>/^(ota-)?FM-1$/.test(id.model)&&(!filter||filter(id)))
    if(found&&this.expected){
      const {link,id}=found,d=this.expected
      if(d.identity!==id.text||d.input!==link.input||d.output!==link.output||d.lost){
        link.close()
        throw Error('设备已更换，请重新连接。')
      }
      this.expected=null
    }
    return found
  }
}
async function checkedImage(t){
  check(await sha256hex(t.bytes)===t.hash && productOf(t.bytes)===t.product,'固件校验失败，请重新下载。')
  return logicalImage(t.bytes)
}
async function connect(){
  check(window.isSecureContext && crypto.subtle && navigator.requestMIDIAccess,
    '请用桌面版 Chrome 或 Edge 打开下载的 HTML，或通过 localhost 打开。')
  await checkedImage(target)
  say('正在读取设备型号和固件版本…')
  access=await navigator.requestMIDIAccess({sysex:true})
  const updater=new SingleUpdater(access)
  const dev=await updater.find()
  check(dev,'未找到 FM-1。请检查数据线、MIDI 权限和端口占用。')
  dev.link.close()
  const identity=dev.id.text,loader=dev.id.model==='ota-FM-1'
  const {input,output}=dev.link
  device={identity,loader,input,output,updater,lost:false}
  access.onstatechange=()=>{
    if(device&&!writing&&[device.input,device.output].some(p=>p.state==='disconnected')){
      device.lost=true
      if(!busy){reset();say('设备已断开，请重新连接。',null,true)}
    }
  }
  // The identity names the release, not the exact build. Reinstall only
  // after the same package, device and explicit confirmation checks.
  if(identity===lsTarget.product&&target===lsTarget){
    say('设备已是 LS09。可重新安装本页的同版本固件，更新面板操作。')
    ready('新收藏格式不读取旧版收藏。我已记录需要保留的演绎，确认重新安装。')
    return
  }
  if(identity===target.product){
    say('已核对设备版本　'+identity+'。当前已安装'+target.title+'。')
    reset()
    return
  }
  const liushang=identity===lsTarget.product||['FM-1_76830001','FM-1_76830002','FM-1_76830003','FM-1_76830004','FM-1_76830005','FM-1_76830006','FM-1_76830007','FM-1_76830008'].includes(identity)
  check(target===lsTarget||loader||liushang,'仅可从流觞 LS01 至 LS09 切回丝竹 SZ53。')
  say(identity+'　→　'+target.title)
  if(loader)ready('我确认上次中断时写入的是同一个'+target.title+'固件包。')
  else if(liushang)ready('我已记录需要保留的流觞版本。切换后可能无法读取原收藏。')
  else if(/^FM-1_01[56]$/.test(identity))ready('原厂固件不提供自动备份。我已另行保存工程和采样。')
  else{
    const port=new BackupConnection(input,output)
    try{
      const info=await port.request([1,[]],{timeout:4000})
      device.version=String.fromCharCode(...info.slice(0,24)).split('\0')[0].trim()
      check(/^(SiZhu SZ\d+|FELUCCA .+)$/.test(device.version),'设备固件无法识别，已停止。')
    }finally{port.close()}
    stage='backup'
    say(device.version+'　→　'+target.title+'。请先保存完整备份。')
  }
}
function stillHere(){
  onePair(access)
  check(device&&!device.lost&&[device.input,device.output].every(p=>p.state==='connected'),
        '设备已断开，请重新连接。')
}
async function backup(){
  stillHere()
  const {input,output,version}=device
  const port=new BackupConnection(input,output)
  try{
    const data=await captureBackup((req,opt)=>port.request(req,opt),version,
      (n,total)=>say('备份工程、设置与用户采样…',n/total))
    stillHere()
    const link=document.createElement('a')
    link.href=URL.createObjectURL(new Blob([JSON.stringify(data)],{type:'application/json'}))
    link.download='FM1-backup-'+Date.now()+'.json'
    link.click()
    setTimeout(()=>URL.revokeObjectURL(link.href),30000)
    say(version+' 备份校验通过。请检查下载目录中的 JSON 文件。')
    ready('我已确认完整备份已下载，准备安装'+target.title+'。')
  }finally{port.close()}
}
async function install(){
  check($('ack').checked,'请先核对备份与目标版本。')
  const image=await checkedImage(target)
  stillHere()
  const {loader,updater}=device
  updater.expected=device
  const step=(key,n)=>{
    const names={start:'开始升级',verify:'检查固件',loader:'等待加载器',write:'写入固件',reboot:'等待重启',done:'核对版本'}
    const pct=key==='start' ? 0 : key==='verify' ? Math.min(.1,n/800) :
      key==='loader' ? .1 : key==='write' ? .1+.86*Math.min(1,n/2400) : .98
    say(names[key]+'… 请保持 USB 连接。',pct)
  }
  writing=true
  $('upgradeMark').hidden=target!==lsTarget
  try{
    if(loader)check(await updater.resume(image,step,target.product),'未完成写入。请使用同一固件包续传。')
    else await updater.install(image,target.product,step)
    say('安装完成，已回读 '+target.product+'。'+(target===lsTarget?'按 PLAY 开始演奏。':'请在丝竹固件页按需恢复备份。'),1)
    reset()
  }finally{writing=false;$('upgradeMark').hidden=true}
}
async function run(task){
  if(busy)return
  busy=true
  paint()
  try{await task()}
  catch(e){
    reset()
    const message=e.name==='NotAllowedError'?'请允许浏览器访问 MIDI 设备。':
      e.code==='mismatch'?'设备回读版本与目标不符，未确认安装成功。':e.message
    say(message,null,true)
  }finally{busy=false;paint()}
}
$('go').onclick=()=>run({connect,backup,confirm:install}[stage])
$('again').onclick=()=>{reset();say('请重新连接 FM-1。')}
$('ack').onchange=paint
$('file').onchange=()=>run(async()=>{
  const file=$('file').files[0]
  $('file').value=''
  if(!file)return
  reset()
  check(file.size===612216,'请选择官方发布的 sizhu-sz0053.fwsc。')
  const candidate={...szTarget,bytes:new Uint8Array(await file.arrayBuffer())}
  await checkedImage(candidate)
  target=candidate
  say('官方 SZ53 文件校验通过，请连接当前运行流觞的 FM-1。')
})
$('reset').onclick=()=>{target=lsTarget;reset();say('已切回内置的流觞固件。')}
$('sim').hidden=!/^https?:$/.test(window.location?.protocol)
window.onbeforeunload=e=>{if(writing){e.preventDefault();e.returnValue=''}}
paint()
