// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// The stock BSP models the actual LCD commands and checks its own text,
// progress and cable recovery. Also exercise our loader's hooks on it.
#include <assert.h>
#define main bsp_panel_test
#include "bsp/tests/ldr_screen_test.c"
#undef main
static unsigned fm1_lcd_timeouts;
#include "../firmware/update_screen.h"
static void check_seal(void){
    for(int y=0;y<LS_SEAL_H;y++)for(int x=0;x<LS_SEAL_W;x++){
        int i=ls_seal_pixel(x,y);
        assert(frame[y+LS_SEAL_Y][x+LS_SEAL_X]==(i?ls_seal_rgb[i]:SCR_BG));
    }
}
static void capture(FILE *file){
    check_seal();
    assert(fwrite(frame,sizeof frame,1,file)==1);
}
int main(void){
    if(bsp_panel_test())return 1;
    FILE *file=fopen(".build/update.rgb565","wb");
    assert(file);reset();ls_loader_screen();check_seal();
    ls_loader_progress(0,1);ls_loader_progress(42,100);
    screen("UPDATING","DO NOT UNPLUG","42%",42*SCR_BAR_W/100,__LINE__);
    capture(file);
    for(int i=0;i<(int)SCR_LOST_POLLS;i++)ls_loader_poll(0);
    screen("USB LOST","RECONNECT THE CABLE","42%",42*SCR_BAR_W/100,__LINE__);
    capture(file);
    ls_loader_poll(1);ls_loader_progress(21,100);check_seal();
    screen("UPDATING","DO NOT UNPLUG","42%",42*SCR_BAR_W/100,__LINE__);
    ls_loader_done();
    screen("DONE","RESTARTING","100%",SCR_BAR_W,__LINE__);
    capture(file);
    fclose(file);
    fm1_lcd_timeouts=1;sent=0;
    ls_loader_poll(1);ls_loader_progress(1,1);ls_loader_done();
    assert(!sent);
    if(fails)return 1;
    puts("Update LCD: seal, progress, cable loss, reconnect, restart and LCD timeout OK");
}
