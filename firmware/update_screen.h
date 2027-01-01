// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// These hooks only paint. They run in RAM, including the font and seal.
// A panel timeout disables further drawing without interrupting USB.
#pragma once
#include "seal.h"
#ifndef LDR_SCREEN_TEST
#include "../bsp/loader/ldr_screen.c"
#endif

static void ls_loader_screen(void){
    ldr_screen_init();
    if(fm1_lcd_timeouts)return;
    _Static_assert(sizeof scr_strip>=LS_SEAL_W*LS_SEAL_H*2,"seal fits LCD stripe");
    ls_seal_pack(scr_strip,SCR_BG);
    scr_window(LS_SEAL_X,LS_SEAL_Y,LS_SEAL_X+LS_SEAL_W-1,LS_SEAL_Y+LS_SEAL_H-1);
    scr_data(scr_strip,LS_SEAL_W*LS_SEAL_H*2);
}
static void ls_loader_poll(int received){
    if(fm1_lcd_timeouts)return;
    if(received)ldr_screen_heard();
    else ldr_screen_tick();
}
static void ls_loader_progress(uint32_t done,uint32_t total){
    if(!fm1_lcd_timeouts)ldr_screen_progress(done,total);
}
static void ls_loader_done(void){
    if(!fm1_lcd_timeouts)ldr_screen_done();
}
