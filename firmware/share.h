// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// A compact transport encoding of the slot, with its own transmission check.
// Keep this prefix short enough to fit the 240 px LCD with a four-module margin.
#pragma once
#include "startup.h"
#ifndef LS_SHARE_BASE
#define LS_SHARE_BASE "https://sizhu.org/l?"
#endif
// One or two hex digits for the title byte, followed by # and the token.
enum { LS_TOKEN_LEN=32, LS_URL_MAX=sizeof LS_SHARE_BASE-1+2+1+LS_TOKEN_LEN };
_Static_assert(LS_CORE_BYTES+2==24 && LS_CORE_BYTES<=LS_SLOT_BYTES && LS_URL_MAX<=60,"share URL exceeds QR version 5-Q");
static uint16_t ls_share_crc(const uint8_t *p){
    uint16_t crc=0xffff;
    for(unsigned i=0;i<LS_CORE_BYTES;i++){
        crc^=(uint16_t)p[i]<<8;
        for(int j=0;j<8;j++)crc=(crc<<1)^((crc&0x8000)?0x1021:0);
    }
    return crc;
}
static int ls_share_url(const LS_Slot *s,char *out){
    char *start=out;
    static const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    uint8_t bytes[24];
    for(unsigned i=0;i<LS_CORE_BYTES;i++)bytes[i]=s->bytes[i];
    uint16_t crc=ls_share_crc(bytes);
    bytes[22]=crc>>8;bytes[23]=crc;
    for(unsigned i=0;i<sizeof LS_SHARE_BASE-1;i++)*out++=LS_SHARE_BASE[i];
    static const char hex[]="0123456789abcdef";
    const unsigned theme=bytes[LS_TITLE_OFFSET];
    if(theme>=16)*out++=hex[theme>>4];
    *out++=hex[theme&15];
    *out++='#';
    for(int i=0;i<24;i+=3){
        uint32_t bits=((uint32_t)bytes[i]<<16)|(bytes[i+1]<<8)|bytes[i+2];
        for(int j=18;j>=0;j-=6)*out++=alphabet[(bits>>j)&63];
    }
    *out=0;
    return (int)(out-start);
}
