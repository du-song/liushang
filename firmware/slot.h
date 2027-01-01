// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// One canonical layout for device, backup and QR. See docs/storage.md.
#pragma once
#include "startup.h"
enum { LS_FX_STEPS=7 };
static void ls_put32(uint8_t *dst,uint32_t v){
    for(int i=0;i<4;i++){dst[i]=v&255u;v>>=8;}
}
static uint32_t ls_get32(const uint8_t *src){
    uint32_t v=0;
    for(int i=4;i;i--)v=(v<<8)|src[i-1];
    return v;
}
static void ls_pack(LS_Slot *slot,const LS_Take *t){
    *slot=(LS_Slot){{0}};
    uint8_t *p=slot->bytes;
    p[0]=LS_TAKE_FORMAT;
    p[LS_TITLE_OFFSET]=t->id;
    p[2]=t->bpm;
    p[3]=t->palette|(t->ambient<<4);
    ls_put32(p+LS_SEED_OFFSET,t->seed);
    uint32_t knobs=(uint32_t)t->answer<<28;
    unsigned controls=((t->parts-1)<<12)|(t->ambLevel<<14);
    for(int j=0;j<4;j++){
        p[LS_VOICE_OFFSET+j]=t->patch[j];
        p[12+j]=t->level[j]|(((t->muted>>j)&1)<<7);
        knobs|=(uint32_t)t->knob[j]<<(7*j);
        controls|=t->fx[j]<<(3*j);
    }
    ls_put32(p+16,knobs);
    p[20]=controls&255u;
    p[21]=controls>>8;
}
static int ls_unpack(LS_Take *t,const LS_Slot *slot){
    const uint8_t *p=slot->bytes;
    if(p[0]!=LS_TAKE_FORMAT||p[2]<40||p[2]>160)return 0;
    for(unsigned i=LS_CORE_BYTES;i<sizeof *slot;i++)if(p[i])return 0;
    uint32_t knobs=ls_get32(p+16);
    unsigned controls=p[20]|(p[21]<<8);
    if((knobs>>29)||(controls>>14)>LS_AMB_HIGH)return 0;
    t->id=p[LS_TITLE_OFFSET];
    t->bpm=p[2];
    t->palette=p[3]&15;
    t->ambient=p[3]>>4;
    t->seed=ls_get32(p+LS_SEED_OFFSET);
    t->answer=knobs>>28;
    t->parts=1+((controls>>12)&3);
    t->ambLevel=controls>>14;
    t->muted=0;
    for(int j=0;j<4;j++){
        t->patch[j]=p[LS_VOICE_OFFSET+j];
        t->level[j]=p[12+j]&127;
        t->muted|=(p[12+j]>>7)<<j;
        t->knob[j]=(knobs>>(7*j))&127;
        if(t->knob[j]>100)return 0;
        t->fx[j]=(controls>>(3*j))&7;
    }
    return 1;
}
