// SPDX-License-Identifier: AGPL-3.0-only
// Wire layout 1. Each title and each instrument has its own byte. IDs are
// permanent Liushang IDs. Resolve voices via voices.json only at the DSP
// boundary. Multi-byte fields are LE.
#pragma once
#include "startup.h"
enum { LS_LAYOUT=1, LS_RENDERER=2, LS_FX_STEPS=7 };
static void ls_put32(uint8_t *dst,uint32_t v){
    for(int i=0;i<4;i++){dst[i]=v&255u;v>>=8;}
}
static uint32_t ls_get32(const uint8_t *src){
    uint32_t v=0;
    for(int i=4;i;i--)v=(v<<8)|src[i-1];
    return v;
}
// The optional spatial controls occupy the previously invalid palette codes
// 4..6. With automatic FX the original bytes (including fine knob positions)
// remain untouched. No change to IDs, volume, seed, CRC, or the USB book.
// Freeze the off-grid values used by the original score, independent of any
// future change to the presets. Codes 0..20 are the 5-percent detents.
static const uint8_t ls_fine[3][11]={
    {32,36,39,42,43,47,48,52,54,59,255},
    {28,34,38,41,43,52,57,61,255,255,255},
    {17,18,21,22,23,26,27,32,34,36,43}
};
static int ls_knob_code(int i,int n){
    if(i&&n%5)for(int j=0;j<11;j++)if(ls_fine[i-1][j]==n)return 21+j;
    return (n+2)/5;
}
static int ls_knob_value(int i,int code){
    return code<=20?code*5:i?ls_fine[i-1][code-21]:255;
}
static int ls_custom_fx(const LS_Take *t){
    return t->fx[0]|t->fx[1]|t->fx[2]|t->fx[3];
}
static void ls_pack(LS_Slot *slot,const LS_Take *t){
    *slot=(LS_Slot){{0}};
    uint8_t *p=slot->bytes;
    p[0]=LS_LAYOUT;p[1]=LS_RENDERER&255;p[2]=LS_RENDERER>>8;
    ls_put32(p+3,t->seed);
    p[7]=t->id;p[8]=t->bpm;
    p[9]=(t->palette&3)|((t->parts-1)<<3)|((t->ambient&3)<<5);
    // Byte 22: attenuation (0 = the original high level), upper ambience
    // and texture bits. Bits 6..7 and the last five bytes stay zero.
    p[22]=(LS_AMB_HIGH-t->ambLevel)|(t->ambient&12)|((t->palette&12)<<2);
    uint32_t a=(uint32_t)t->muted<<28,b=(uint32_t)t->answer<<28;
    for(int j=0;j<4;j++){
        a|=(uint32_t)t->knob[j]<<(7*j);
        b|=(uint32_t)t->level[j]<<(7*j);
        p[18+j]=t->patch[j];
    }
    if(ls_custom_fx(t)){
        // K1 and shimmer share 7 bits. The two intermediate shimmer
        // positions (38 and 53) use the spare bit in the flags byte.
        // This keeps every previously shared sound at its original level.
        unsigned pos=ls_knob_code(0,t->knob[0]),shim=t->fx[3];
        int middle=shim==5||shim==6;
        if(middle)p[9]|=0x80;
        unsigned pair=middle?pos*2+(shim-5):pos*6+(shim==7?5:shim);
        uint32_t q=pair<<15;
        for(int i=0;i<3;i++){
            q|=(uint32_t)ls_knob_code(i+1,t->knob[i+1])<<(5*i);
            q|=(uint32_t)t->fx[i]<<(22+3*i);
        }
        p[9]|=4;
        a=(a&0xf0000000u)|(q&0x0fffffffu);
        b|=(q>>28)<<29;
    }
    ls_put32(p+10,a);ls_put32(p+14,b);
}
static int ls_unpack(LS_Take *t,const LS_Slot *slot){
    const uint8_t *p=slot->bytes;
    unsigned renderer=p[1]|(p[2]<<8);
    if(p[0]!=LS_LAYOUT||renderer!=LS_RENDERER)return 0;
    uint32_t a=ls_get32(p+10),b=ls_get32(p+14);
    t->seed=ls_get32(p+3);t->id=p[7];t->bpm=p[8];
    for(unsigned i=LS_USED_BYTES;i<sizeof *slot;i++)if(p[i])return 0;
    if((p[22]&0xc0)||(p[22]&3)>LS_AMB_HIGH)return 0;
    t->ambLevel=LS_AMB_HIGH-(p[22]&3);
    t->palette=(p[9]&3)|((p[22]>>2)&12);t->parts=1+((p[9]>>3)&3);
    int middle=p[9]&0x80;
    t->ambient=((p[9]>>5)&3)|(p[22]&12);
    int spatial=p[9]&4;
    if(middle&&!spatial)return 0;
    t->muted=a>>28;t->answer=spatial?(b>>28)&1:b>>28;
    if(t->bpm<40||t->bpm>160||t->answer>1)return 0;
    for(int j=0;j<4;j++){
        t->knob[j]=(a>>(7*j))&127;
        t->level[j]=(b>>(7*j))&127;
        t->patch[j]=p[18+j];
        t->fx[j]=0;
        if(!spatial&&t->knob[j]>100)return 0;
    }
    if(spatial){
        uint32_t q=(a&0x0fffffffu)|((b>>29)<<28);
        unsigned pair=(q>>15)&127;
        unsigned radix=middle?2:6;
        if(pair>=21*radix)return 0;
        t->knob[0]=(pair/radix)*5;
        unsigned step=pair%radix;
        t->fx[3]=middle?5+step:step==5?7:step;
        for(int i=0;i<3;i++){
            t->fx[i]=(q>>(22+3*i))&7;
            t->knob[i+1]=ls_knob_value(i+1,(q>>(5*i))&31);
            if(t->knob[i+1]>100)return 0;
        }
        if(!ls_custom_fx(t))return 0; // one canonical encoding
    }
    return 1;
}
