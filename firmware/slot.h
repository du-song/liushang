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
static void ls_pack(LS_Slot *slot,const LS_Take *t){
    uint8_t *p=slot->bytes;
    unsigned renderer=t->original?1:LS_RENDERER;
    p[0]=LS_LAYOUT;p[1]=renderer&255;p[2]=renderer>>8;
    ls_put32(p+3,t->seed);
    p[7]=t->id;p[8]=t->bpm;
    p[9]=t->palette|((t->parts-1)<<3)|(t->ambient<<5)|(t->flow<<7);
    uint32_t a=(uint32_t)t->muted<<28,b=(uint32_t)t->answer<<28;
    for(int j=0;j<4;j++){
        a|=(uint32_t)t->knob[j]<<(7*j);
        b|=(uint32_t)t->level[j]<<(7*j);
        p[18+j]=t->patch[j];
    }
    ls_put32(p+10,a);ls_put32(p+14,b);
}
static int ls_unpack(LS_Take *t,const LS_Slot *slot){
    const uint8_t *p=slot->bytes;
    unsigned renderer=p[1]|(p[2]<<8);
    if(p[0]!=LS_LAYOUT||(renderer!=1&&renderer!=LS_RENDERER))return 0;
    t->original=renderer==1;
    uint32_t a=ls_get32(p+10),b=ls_get32(p+14);
    t->seed=ls_get32(p+3);t->id=p[7];t->bpm=p[8];
    t->palette=p[9]&7;t->parts=1+((p[9]>>3)&3);
    t->ambient=(p[9]>>5)&3;t->flow=p[9]>>7;
    t->muted=a>>28;t->answer=b>>28;
    if(t->palette>=3||t->bpm<40||t->bpm>160||t->answer>1)return 0;
    for(int j=0;j<4;j++){
        t->knob[j]=(a>>(7*j))&127;
        t->level[j]=(b>>(7*j))&127;
        t->patch[j]=p[18+j];
        if(t->knob[j]>100)return 0;
    }
    return 1;
}
