// SPDX-License-Identifier: AGPL-3.0-only
const broken=['链接不完整或已损坏，请重新扫描流觞的二维码。','This link is incomplete or damaged. Scan the QR code again.']
function decodeToken(token){
 if(!/^[A-Za-z0-9_-]{32}$/.test(token))return {error:broken}
 const base64=token.replace(/-/g,'+').replace(/_/g,'/')
 const raw=atob(base64)
 if(btoa(raw).replace(/=+$/,'')!==base64)return {error:broken}
 const d=Uint8Array.from(raw,x=>x.charCodeAt(0))
 const body=d.subarray(0,-2)
 let crc=65535
 for(const b of body){
  crc^=b<<8
  for(let j=0;j<8;j++)crc=((crc<<1)^(crc&32768?0x1021:0))&65535
 }
 if(crc!==(d[d.length-2]<<8|d[d.length-1]))return {error:broken}
 const payload=new Uint8Array(28)
 payload.set(body)
 // The 10xxxxxx header carries byte 22. Zero retains the original header.
 if((body[0]&192)===128&&(body[0]&63)&&(body[0]&3)!==3){
  payload[0]=1;payload[22]=body[0]&63
 }
 if(payload[0]!==1||payload[1]!==2||payload[2]!==0){
  return {error:['不支持此链接，请从流觞重新分享。','Unsupported link. Share again from LiuShang.']}
 }
 return {take:payload}
}
