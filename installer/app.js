// SPDX-License-Identifier: AGPL-3.0-only
const $=id=>document.getElementById(id)
const lsTarget={title:['流觞 LS09','Liushang LS09'],product:'FM-1_76830009',hash:lsHash,bytes:lsBytes}
const szTarget={title:['丝竹 SZ53','SiZhu SZ53'],product:'FM-1_89640053',
  hash:'955fab53c96aebdb68875cd58f10104a0ad4841653a897a33f4057135e43b68f'}
let target=lsTarget, stage='connect', device, access, busy=false, writing=false
let statusText=['允许 MIDI 访问，首次连接只读。','Allow MIDI access. Connecting only reads the device.']
let noteText=['','']
function problem(labels){
  return Object.assign(new Error(L(...labels)),{labels})
}
const check=(ok,labels)=>{if(!ok)throw problem(labels)}
function say(labels,fraction,error=false){
  statusText=labels
  $('state').textContent=L(...labels)
  $('state').className=error?'bad':''
  $('bar').hidden=fraction==null
  if(fraction!=null)$('bar').value=fraction
}
function paint(){
  const title=L(...target.title)
  $('install').textContent=L('安装','Install ')+title
  $('state').textContent=L(...statusText)
  $('note').textContent=L(...noteText)
  const confirm=stage==='confirm'
  $('safety').hidden=!confirm
  const action=confirm&&device.loader?L('继续写入','Resume '):
    confirm&&device.identity===target.product?L('重新安装','Reinstall '):L('安装','Install ')
  $('go').textContent=busy?L('正在处理…','Working…'):stage==='backup'?L('备份到本机','Download backup'):
    confirm?action+title:L('连接 FM-1','Connect FM-1')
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
  noteText=note
  $('ack').checked=false
  stage='confirm'
}
function onePair(midi){
  const names=/fm-1|felucca|^ota[- ]|composite|sinco|usb-midi/i
  const ports=group=>[...group.values()].filter(p=>p.state!=='disconnected'&&names.test(p.name))
  check(ports(midi.inputs).length<=1 && ports(midi.outputs).length<=1,
    ['发现多个可能的 MIDI 端口。请仅连接一台 FM-1。', 'Multiple MIDI ports found. Connect only one FM-1.'])
}
class SingleUpdater extends Updater{
  async find(filter){
    onePair(this.access)
    const found=await super.find(id=>/^(ota-)?FM-1$/.test(id.model)&&(!filter||filter(id)))
    if(found&&this.expected){
      const {link,id}=found,d=this.expected
      if(d.identity!==id.text||d.input!==link.input||d.output!==link.output||d.lost){
        link.close()
        throw problem(['设备已更换，请重新连接。', 'The device changed. Connect again.'])
      }
      this.expected=null
    }
    return found
  }
}
async function checkedImage(t){
  check(await sha256hex(t.bytes)===t.hash && productOf(t.bytes)===t.product,['固件校验失败，请重新下载。', 'Firmware verification failed. Download the file again.'])
  return logicalImage(t.bytes)
}
async function connect(){
  check(window.isSecureContext && crypto.subtle && navigator.requestMIDIAccess,
    ['请用桌面版 Chrome 或 Edge 打开下载的 HTML，或通过 localhost 打开。', 'Open the downloaded HTML in desktop Chrome or Edge, or serve it from localhost.'])
  await checkedImage(target)
  say(['正在读取设备型号和固件版本…', 'Reading the model and firmware version…'])
  access=await navigator.requestMIDIAccess({sysex:true})
  const updater=new SingleUpdater(access)
  const dev=await updater.find()
  check(dev,['未找到 FM-1。请检查数据线、MIDI 权限和端口占用。', 'FM-1 not found. Check the USB data cable, MIDI permissions and other MIDI apps.'])
  dev.link.close()
  const identity=dev.id.text,loader=dev.id.model==='ota-FM-1'
  const {input,output}=dev.link
  device={identity,loader,input,output,updater,lost:false}
  access.onstatechange=()=>{
    if(device&&!writing&&[device.input,device.output].some(p=>p.state==='disconnected')){
      device.lost=true
      if(!busy){reset();say(['设备已断开，请重新连接。', 'The FM-1 disconnected. Connect again.'],null,true)}
    }
  }
  // The identity names the release, not the exact build. Reinstall only
  // after the same package, device and explicit confirmation checks.
  if(identity===lsTarget.product&&target===lsTarget){
    say(['设备已是 LS09。可重新安装本页的同版本固件，更新再演绎和编曲。', 'LS09 is already installed. Reinstall this build to update the arrangements.'])
    ready(['本次保留扫码版 LS09 的收藏格式。我已备份重要演绎，确认重新安装。', 'This update supports saved takes from QR-enabled LS09. I have backed up important takes and want to reinstall.'])
    return
  }
  if(identity===target.product){
    say(['已核对设备版本　'+identity+'。当前已安装'+target.title[0]+'。',identity+' verified. '+target.title[1]+' is already installed.'])
    reset()
    return
  }
  const liushang=identity===lsTarget.product||['FM-1_76830001','FM-1_76830002','FM-1_76830003','FM-1_76830004','FM-1_76830005','FM-1_76830006','FM-1_76830007','FM-1_76830008'].includes(identity)
  check(target===lsTarget||loader||liushang,['仅可从流觞 LS01 至 LS09 切回丝竹 SZ53。', 'Only Liushang LS01 through LS09 can switch back to SiZhu SZ53 here.'])
  say(target.title.map(title=>identity+' → '+title))
  if(loader)ready(['我确认上次中断时写入的是同一个'+target.title[0]+'固件包。','I confirm this is the same '+target.title[1]+' package used for the interrupted update.'])
  else if(liushang)ready(['我已记录需要保留的流觞版本。切换后可能无法读取原收藏。', 'I have recorded the takes I need. Saved takes may be unreadable after switching.'])
  else if(/^FM-1_01[56]$/.test(identity))ready(['原厂固件不提供自动备份。我已另行保存工程和采样。', 'The factory firmware cannot back up automatically. I have saved my projects and samples separately.'])
  else{
    const port=new BackupConnection(input,output)
    try{
      const info=await port.request([1,[]],{timeout:4000})
      device.version=String.fromCharCode(...info.slice(0,24)).split('\0')[0].trim()
      check(/^(SiZhu SZ\d+|FELUCCA .+)$/.test(device.version),['设备固件无法识别，已停止。', 'Unrecognized firmware. Installation stopped.'])
    }finally{port.close()}
    stage='backup'
    say([device.version+' → '+target.title[0]+'。请先保存完整备份。',device.version+' → '+target.title[1]+'. Download a full backup first.'])
  }
}
function stillHere(){
  onePair(access)
  check(device&&!device.lost&&[device.input,device.output].every(p=>p.state==='connected'),
        ['设备已断开，请重新连接。', 'The FM-1 disconnected. Connect again.'])
}
async function backup(){
  stillHere()
  const {input,output,version}=device
  const port=new BackupConnection(input,output)
  try{
    const data=await captureBackup((req,opt)=>port.request(req,opt),version,
      (n,total)=>say(['备份工程、设置与用户采样…', 'Backing up projects, settings and user samples…'],n/total))
    stillHere()
    const link=document.createElement('a')
    link.href=URL.createObjectURL(new Blob([JSON.stringify(data)],{type:'application/json'}))
    link.download='FM1-backup-'+Date.now()+'.json'
    link.click()
    setTimeout(()=>URL.revokeObjectURL(link.href),30000)
    say([version+' 备份校验通过。请检查下载目录中的 JSON 文件。',version+' backup verified. Check your downloads for the JSON file.'])
    ready(['我已确认完整备份已下载，准备安装'+target.title[0]+'。','I have checked that my full backup downloaded and am ready to install '+target.title[1]+'.'])
  }finally{port.close()}
}
async function install(){
  check($('ack').checked,['请先核对备份与目标版本。', 'Check the backup and target version before continuing.'])
  const image=await checkedImage(target)
  stillHere()
  const {loader,updater}=device
  updater.expected=device
  const step=(key,n)=>{
    const names={start:['开始升级','Starting update'],verify:['检查固件','Checking firmware'],
      loader:['等待加载器','Waiting for loader'],write:['写入固件','Writing firmware'],
      reboot:['等待重启','Waiting for restart'],done:['核对版本','Verifying version']}
    const pct=key==='start' ? 0 : key==='verify' ? Math.min(.1,n/800) :
      key==='loader' ? .1 : key==='write' ? .1+.86*Math.min(1,n/2400) : .98
    say([names[key][0]+'… 请保持 USB 连接。',names[key][1]+'… Keep USB connected.'],pct)
  }
  writing=true
  $('upgradeMark').hidden=target!==lsTarget
  try{
    if(loader)check(await updater.resume(image,step,target.product),['未完成写入。请使用同一固件包续传。', 'The write is incomplete. Resume with the same firmware package.'])
    else await updater.install(image,target.product,step)
    say(['安装完成，已回读 '+target.product+'。'+(target===lsTarget?'按 PLAY 开始演奏。':'请在丝竹固件页按需恢复备份。'),
         'Installed and verified '+target.product+'. '+(target===lsTarget?'Press PLAY to begin.':'Use the SiZhu firmware page to restore your backup.')],1)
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
    say(errorLabels(e),null,true)
  }finally{busy=false;paint()}
}
$('go').onclick=()=>run({connect,backup,confirm:install}[stage])
$('again').onclick=()=>{reset();say(['请重新连接 FM-1。', 'Reconnect the FM-1.'])}
$('ack').onchange=paint
$('file').onchange=()=>run(async()=>{
  const file=$('file').files[0]
  $('file').value=''
  if(!file)return
  reset()
  check(file.size===612216,['请选择官方发布的 sizhu-sz0053.fwsc。', 'Select the official sizhu-sz0053.fwsc file.'])
  const candidate={...szTarget,bytes:new Uint8Array(await file.arrayBuffer())}
  await checkedImage(candidate)
  target=candidate
  say(['官方 SZ53 文件校验通过，请连接当前运行流觞的 FM-1。', 'SZ53 verified. Connect the FM-1 running Liushang.'])
})
$('reset').onclick=()=>{target=lsTarget;reset();say(['已切回内置的流觞固件。', 'The bundled Liushang firmware is selected.'])}
$('sim').hidden=!/^https?:$/.test(window.location?.protocol)
window.onbeforeunload=e=>{if(writing){e.preventDefault();e.returnValue=''}}
function errorLabels(e){
  if(e.labels)return e.labels
  if(e.name==='NotAllowedError'||e.name==='SecurityError')return ['请允许浏览器访问 MIDI 设备。','Allow this browser to access MIDI devices.']
  const known={
    mismatch:['设备回读版本与目标不符，未确认安装成功。','The version read back differs from the target. Installation could not be verified.'],
    model:['固件与设备型号不匹配。','This firmware is for a different model.'],
    notfound:['未找到设备，请检查连接。','FM-1 not found. Check the USB connection.'],
    badreq:['写入请求异常，已停止。','Invalid write request. Update stopped.'],
    noloader:['未检测到加载器，请重新连接并用同一固件包继续。','Loader not found. Reconnect and resume with the same package.'],
    noreturn:['重启后未检测到设备，请重新开机。','FM-1 did not reconnect. Turn it off and on again.']
  }
  if(Object.hasOwn(known,e.code))return known[e.code]
  if(e.code==='lost'||e.code==='stopped')return ['更新中断，请重新连接并使用同一固件包继续。','Update interrupted. Reconnect and resume with the same package.']
  if(e.message==='Stop playback first')return ['请先停止演奏。','Stop playback first.']
  if(/backup|archive|sample/i.test(e.message))return ['未能完成备份，请停播、检查连接后重试。',e.message]
  return ['操作失败，请检查设备连接与 MIDI 权限后重试。','Could not complete this step. Check the connection and MIDI permissions.']
}
bindLanguage(()=>{
  document.title=L('流觞 · FM-1 固件安装','Liushang · FM-1 firmware installer')
  $('art').alt=L('《流水》引子','Flowing Water, opening section')
  $('upgradeMark').alt=L('流觞','Liushang')
  $('bar').setAttribute('aria-label',L('备份或写入进度','Backup or installation progress'))
  $('file').setAttribute('aria-label',L('选择丝竹 SZ53 固件','Choose the SiZhu SZ53 firmware'))
  $('backupHelp').href='https://sizhu.org/'+L('zh-hans/','')+'firmware/'
  paint()
})
