// SPDX-License-Identifier: AGPL-3.0-only
// A compact transport encoding of the slot, with its own transmission check.
// Keep this prefix short enough to fit the 240 px LCD with a four-module margin.
#pragma once
#include "startup.h"
#ifndef LS_SHARE_BASE
#define LS_SHARE_BASE "https://sizhu.org/l?t="
#endif
enum { LS_TOKEN_LEN=32, LS_URL_MAX=sizeof LS_SHARE_BASE-1+4+LS_TOKEN_LEN };
_Static_assert(LS_CORE_BYTES+2==24 && LS_USED_BYTES==23 && LS_URL_MAX<=84,"share URL exceeds QR version 5-M");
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
    // The high-bit namespace 10xxxxxx carries the six extension bits of
    // layout 1 without growing the QR. A zero extension keeps old links exact.
    if(s->bytes[22])bytes[0]=0x80|s->bytes[22];
    uint16_t crc=ls_share_crc(bytes);
    bytes[22]=crc>>8;bytes[23]=crc;
    for(unsigned i=0;i<sizeof LS_SHARE_BASE-1;i++)*out++=LS_SHARE_BASE[i];
    // Keep the original 00..99 URLs, then use three digits. Only the theme reaches the server.
    const unsigned theme=bytes[7];
    if(theme>=100)*out++='0'+theme/100;
    *out++='0'+theme/10%10;
    *out++='0'+theme%10;
    *out++='#';
    for(int i=0;i<24;i+=3){
        uint32_t bits=((uint32_t)bytes[i]<<16)|(bytes[i+1]<<8)|bytes[i+2];
        for(int j=18;j>=0;j-=6)*out++=alphabet[(bits>>j)&63];
    }
    *out=0;
    return (int)(out-start);
}
