// SPDX-License-Identifier: AGPL-3.0-only
// Wire layout 1. Each title and each instrument has its own byte. IDs are
// permanent Liushang IDs. Resolve voices via voices.json only at the DSP
// boundary. Multi-byte fields are LE.
#pragma once
#include "startup.h"
enum { LS_LAYOUT=1, LS_RENDERER=2 };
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
    uint8_t *p=slot->bytes;
    p[0]=LS_LAYOUT;p[1]=LS_RENDERER&255;p[2]=LS_RENDERER>>8;
    ls_put32(p+3,t->seed);
    p[7]=t->id;p[8]=t->bpm;
    p[9]=t->palette|((t->parts-1)<<3)|(t->ambient<<5);
    uint32_t a=(uint32_t)t->muted<<28,b=(uint32_t)t->answer<<28;
    for(int j=0;j<4;j++){
        a|=(uint32_t)t->knob[j]<<(7*j);
        b|=(uint32_t)t->level[j]<<(7*j);
        p[18+j]=t->patch[j];
    }
    if(ls_custom_fx(t)){
        // 31 bits: three 5-bit knobs, 21 x 6 fidelity/shimmer pairs,
        // three 3-bit spatial controls. Split at the mute and answer flags.
        uint32_t q=(ls_knob_code(0,t->knob[0])*6u+t->fx[3])<<15;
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
    t->palette=p[9]&3;t->parts=1+((p[9]>>3)&3);
    if(p[9]&0x80u)return 0; // Reserved in layout 1.
    t->ambient=(p[9]>>5)&3;
    int spatial=p[9]&4;
    t->muted=a>>28;t->answer=spatial?(b>>28)&1:b>>28;
    if(t->palette>=3||t->bpm<40||t->bpm>160||t->answer>1)return 0;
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
        if(pair>=126)return 0;
        t->knob[0]=(pair/6)*5;t->fx[3]=pair%6;
        for(int i=0;i<3;i++){
            t->fx[i]=(q>>(22+3*i))&7;
            t->knob[i+1]=ls_knob_value(i+1,(q>>(5*i))&31);
            if(t->knob[i+1]>100)return 0;
        }
        if(!ls_custom_fx(t))return 0; // one canonical encoding
    }
    return 1;
}
