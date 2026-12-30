// SPDX-License-Identifier: AGPL-3.0-only
// Five misty ridges with increasing contrast and pines in the foreground.
// Indexed at native resolution. C draws ripples and the boat over this plate.
const fs=require('node:fs'),W=240,H=154,img=new Uint8Array(W*H)
let seed=6149
const R=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296)
const {sin,round,floor,abs}=Math
function dot(x,y,c){
 x=round(x);y=round(y)
 if(x>=0&&x<W&&y>=0&&y<H)img[y*W+x]=floor(c)
}
function line(x,y,a,b,c){
 const d=Math.ceil(Math.hypot(a-x,b-y))||1
 for(let i=0;i<=d;i++)dot(x+(a-x)*i/d,y+(b-y)*i/d,c)
}
const clamp=(x,n=15)=>Math.min(n,Math.max(0,x))
const f=(a,b,x)=>clamp((x-a)/(b-a),1)
const washes=[
 'fff8dc f5d49b e8d9b5 98c8b5 ec663f 98aba0 296b62 102e32',
 'ffefdf edbdac e9cad1 b5b6c6 e95637 aa98ab 625678 221f37',
 'fff6dc efd4ad e9c89f c29570 cd3a24 b0967e 744333 311e21',
 'e9f5ef aed8d7 cae2dc 8fbabe fc8757 90b4bd 346080 15293d'
]
function palette(set){
 const c=set.split(' ').map(s=>s.match(/../g).map(i=>parseInt(i,16)))
 return [[0,1],[2,3],[0,4],[0,5],[5,6],[6,7]].flatMap(([a,b])=>
  Array.from({length:16},(_,i)=>{
   const [r,g,b2]=c[a].map((v,j)=>round(v+(c[b][j]-v)*i/15))
   return ((r>>3)<<11)|((g>>2)<<5)|(b2>>3)
  }))
}
for(let y=0;y<H;y++)for(let x=0;x<W;x++){
 const d=Math.hypot(x-161,y-79),cloud=sin(x/23-y*.36)+sin(x/11+y*.75)+sin(x/17-y*.45)
 let c=clamp(f(22,90,y)*15+cloud*2+R()*1.8-f(36,5,d)*8)
 if(d<15.6)c=32+clamp(15-(y-64)*.10+R()+cloud*.5)
 if(y>118)c=16+clamp((y-118)*.4+R()*3)
 dot(x,y,c)
}
function pine(x,y,h,c){
 const tilt=(R()-.5)*h*.35
 line(x,y,x+tilt,y-h,c)
 for(let i=1;i<h*.82;i++){
  const w=(.19*i+.32)*(.45+R()),u=x+tilt*(1-i/h)
  for(let k=-w;k<=w;k+=.6)dot(u+k,y-h+i+abs(k)*.36+R(),c-R()*4)
 }
}
const ridges=[
 [[0,88],[24,72],[47,87],[75,66],[103,89],[129,79],[146,90],[159,99],[185,84],[209,70],[239,77]],
 [[0,70],[16,79],[24,71],[47,90],[60,82],[89,99],[108,86],[130,98],[140,103],[171,100],[202,81],[211,89],[227,69],[239,78]],
 [[0,102],[44,92],[67,106],[83,99],[121,115],[151,109],[169,103],[180,99],[197,88],[215,96],[239,79]],
 [[0,79],[14,89],[23,85],[35,96],[47,98],[70,111],[95,116],[124,120],[161,119],[203,111],[214,103],[239,91]],
 [[0,97],[15,99],[31,112],[59,120],[81,122],[122,127],[155,124],[190,117],[205,116],[224,111],[239,109]]
]
for(const [l,pts] of ridges.entries()){
 const base=[112,115,118,120,123][l],ink=[59,65,71,80,93][l]
 let jitter=0
 for(let x=0;x<W;x++){
  const k=pts.findIndex(p=>p[0]>=x)||1,a=pts[k-1],b=pts[k]
  jitter=jitter*.78+(R()-.5)*2.8
  const h=round(a[1]+(b[1]-a[1])*f(a[0],b[0],x)+jitter+1.2*sin(x*.51+l*2))
  if(h>base)continue
  if(l>=2&&R()<.29)pine(x,h+2,2+R()*(l-1)*2,ink-1)
  for(let y=h;y<=base;y++){
   const grain=sin(x*.78+y*.31)+.8*sin(x*.3+y*.5)+R()*2
   const fade=f(h,base,y)**1.5
   dot(x,y,ink-(ink-51-l*3)*fade+grain*(1-fade*.7))
  }
 }
}
line(188,96,188,115,90)
for(let i=0;i<3;i++){
 let y=102+i*4,w=4+i
 line(188-w,y-1,188+w,y-1,88)
 for(let j=-w;j<=w;j++)line(188+j,y,188+j,y-3*(1-abs(j)/w)**2,88)
 dot(188+w,y-2,88);dot(188-w,y-2,88)
 for(let j=-2;j<=2;j+=2)line(188+j,y,188+j,y+4,86)
}
for(let i=0;i<36;i++)pine(194+R()*46,116-R()*4,3+R()*14,87+round(R()*7))
for(let x=0;x<W;x++){
 if(x<53||x>183)line(x,121,x,122+(R()-.5)*2,81)
 if(x<41)pine(x,122,9+R()*18-x*.35,92)
}
for(let i=0;i<6;i++){
 const x=87+i*6+R()*5,y=77+abs(i-2)*2+R()*4
 line(x-2,y-1,x,y,84);line(x,y,x+2,y-2,84)
}
for(let y=123;y<H;y++)for(let x=0;x<W;x++){
 const dx=(R()-.5)*(2+y-123),edge=abs((x-120)/120)
 if(R()<edge**3.4*(.5+(y-123)/50))dot(x,y,img[(244-y)*W+round(clamp(x+dx,239))]||81)
 if(abs(x-161+dx)<R()*14)dot(x,y,32+R()*8)
}
for(let j=0;j<154;j++){
 const x=R()*239,y=124+R()*29
 line(x,y,x+R()*9,y,R()<.6?0:62)
}
for(let x=0;x<W;x++){
 const h=154-13*(abs(x-116)/121)**6+sin(x*.21)+R()*2
 for(let y=h;y<154;y++)dot(x,y,94)
 if(x>213||x<14)line(x,h+1,x+R()*5-2,h-R()*11,94)
}
const list=a=>'{'+a.join(',')+'}'
fs.writeFileSync('.build/land.h','static const uint16_t washes[4][96]={'+
 washes.map(c=>list(palette(c))).join(',\n')+'};\nstatic const uint8_t hills[]={\n'+
 Array.from({length:H},(_,i)=>img.slice(i*W,(i+1)*W).join(',')).join(',\n')+'};\n')
