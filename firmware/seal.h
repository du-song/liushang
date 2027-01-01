// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// The same two-character seal in the painting, update dialog and RAM loader.
#pragma once
#include <stdint.h>
enum { LS_SEAL_X=8, LS_SEAL_Y=193, LS_SEAL_W=22, LS_SEAL_H=39 };
static const uint16_t ls_seal_rgb[]={0,0xa923,0xf429,0xffb9};
static inline unsigned ls_seal_pixel(int x,int y){
    static const uint16_t text[32]={
        0x0060,0x6020,0x37ff,0x10c0,0x0188,0xc304,0x67fe,0x2003,
        0x0248,0x1248,0x1248,0x2248,0x2248,0x6649,0x6449,0x484f,
        0x1040,0x3e7f,0x24c0,0x4880,0xff7e,0x490c,0x4918,0x7f7f,
        0x4925,0x4925,0x7f49,0x4949,0x4991,0x4911,0x8921,0x8746
    };
    if((x==0||x==21)&&(y==0||y==38))return 0;
    if((x==1&&y>0&&y<38&&y!=13&&y!=32)||
       (x==20&&y>0&&y<38&&y!=20)||
       ((y==1||y==37)&&x>=1&&x<=20))return 2;
    if(x>=3&&x<19&&y>=3&&y<36&&y!=19){
        int row=y-3-(y>19);
        if(text[row]&(0x8000u>>(x-3)))return 3;
    }
    return 1;
}
// Reuse each stage's LCD stripe, in SPI byte order. Never DMA from flash.
static inline void ls_seal_pack(uint16_t *dst,uint16_t bg){
    for(int y=0;y<LS_SEAL_H;y++)for(int x=0;x<LS_SEAL_W;x++){
        unsigned a=ls_seal_pixel(x,y);
        uint16_t c=a?ls_seal_rgb[a]:bg;
        *dst++=(uint16_t)((c<<8)|(c>>8));
    }
}
