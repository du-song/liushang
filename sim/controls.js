// SPDX-License-Identifier: AGPL-3.0-only
// Shared by the hardware panel and the site. No DOM access.
const riverLabels=(()=>{
const turns=[['SELECT','速度','转动调整每分钟拍数'],['ALGORITHM','织体','切换弦歌、长吟、击节'],['PRESETS','选曲','转动换曲 · 演奏中等到下句切换'],['K1','守意','保留母题的程度'],['K2','疏密','伴奏的疏密'],['K3','变化','展开时旋律的变化幅度'],['K4','技法','长音上的点染 · 归零关闭'],['MASTER','音量','总音量']]
const actions=[
 ['FX','空间','按一下调空间，长按恢复推荐'],['SCL','应答','开启后弹两音，停一拍听回应'],['ENV','声部','轮换一至四声部'],
 ['LFO','环境','切换雨声、泉水、竹林或关闭 · Shift'],['EDIT','配器','按一次调音量，再按换乐器 · 1'],['GLO','编曲','回到编曲，调守意、疏密、变化、技法 · 2'],
 ['HOME','','回全画，再按查看速查，长按切换中英文 · Esc'],['SAVE','存取','OCT 选位，再按存入，长按读取 · 3'],['ARP','分享','显示二维码 · 再按返回 · 4'],
 ['SEQ','播放方式','切换主题漫游、下一主题和单曲循环'],['PLAY','播放','播放或暂停 · 空格'],['REC','重新演绎','短按重新演绎，长按回到上一版 · 5'],
 ['OCT −','','降低八度'],['OCT +','','升高八度']]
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
const turnsEn=[
 ['Tempo','Beats per minute'],['Style','Cantabile, Drone or Pulse'],['Piece','Select a piece for the next phrase'],
 ['Fidelity','How closely the melody follows its theme'],['Density','How often the other parts join in'],
 ['Variation','How far the melody develops'],['Ornament','Set to zero for plain notes'],['Volume','Master volume']]
const actionsEn=[
 ['Space','Tap for effects, hold to restore defaults'],['Reply','Play two notes and pause for a beat'],['Parts','Cycle through one to four parts'],
 ['Ambience','Cycle rain, spring water, bamboo and off · Shift'],['Mix','Tap for volume, tap again for instruments · 1'],['Arrange','Return to arrangement controls · 2'],
 ['','Show artwork or quick guide. Hold to switch language · Esc'],['Slots','Choose with OCT, tap to save, hold to load · 3'],['Share','Show or hide the QR code · 4'],
 ['Mode','Cycle through Roam, Next theme and Repeat'],['Play','Play or pause · Space'],['New take','Tap for a new take, hold for the previous one · 5'],
 ['','Octave down'],['','Octave up']]
const blacksEn=['Intro','Theme','Var.','Climax','Return','1','2','3','4','All','Strum']
return {turns,actions,turnsEn,actionsEn,blacks,blacksEn,keys,darkKeys,keyboardKey,controls}
})()
