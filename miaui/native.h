// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Raw joystick layouts for standalone launchers, independent of PortMaster.
// GarlicUI merges the H700 controls into a virtual pad. MinUI's older H700
// driver exposes the D-pad as four buttons. Newer kernels use a hat.
enum Layout { MAPPED, H700, H700_BUTTONS, TRIMUI, GARLIC_PAD };
static enum Layout layout;
static void native_event(const SDL_Event *e,uint32_t now){
    static const int maps[][17]={
        [H700]={A,B,Y,X,L1,R1,SELECT,START,MENU,-1,L2,R2,-1,-1,-1,-1,-1},
        [H700_BUTTONS]={A,B,Y,X,L1,R1,SELECT,START,MENU,L2,R2,-1,-1,UP,LEFT,RIGHT,DOWN},
        [TRIMUI]={B,A,Y,X,L1,R1,SELECT,START,MENU,-1,-1,-1,-1,-1,-1,-1,-1},
        [GARLIC_PAD]={-1,B,A,VOL_DOWN,X,Y,VOL_UP,L1,R1,SELECT,START,MENU,-1,-1,-1,-1,-1}
    };
    if(layout==MAPPED)return;
    if(e->type==SDL_JOYBUTTONDOWN||e->type==SDL_JOYBUTTONUP){
        unsigned n=e->jbutton.button;
        if(n<sizeof maps[0]/sizeof(int))button(maps[layout][n],e->type==SDL_JOYBUTTONDOWN,now);
    }else if(e->type==SDL_JOYHATMOTION&&e->jhat.hat==0){
        unsigned v=e->jhat.value;
        button(LEFT,!!(v&SDL_HAT_LEFT),now);button(RIGHT,!!(v&SDL_HAT_RIGHT),now);
        button(UP,!!(v&SDL_HAT_UP),now);button(DOWN,!!(v&SDL_HAT_DOWN),now);
    }else if(e->type==SDL_JOYAXISMOTION&&(layout==TRIMUI||layout==GARLIC_PAD)){
        int axis=e->jaxis.axis;
        if(axis==2||axis==5)button(axis==2?L2:R2,e->jaxis.value>16000,now);
    }
}
