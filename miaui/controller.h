// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// PortMaster supplies SDL's position-based (Xbox) layout. Use the letters
// printed on the Nintendo-style face buttons of the target handhelds.
static void controller_event(const SDL_Event *e,uint32_t now){
    static const int map[]={
#ifdef __x86_64__
        A,B,X,Y,
#else
        B,A,Y,X,
#endif
        SELECT,MENU,START,-1,-1,L1,R1,UP,DOWN,LEFT,RIGHT
    };
    if(e->type==SDL_CONTROLLERAXISMOTION){
        int axis=e->caxis.axis;
        if(axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT||axis==SDL_CONTROLLER_AXIS_TRIGGERRIGHT)
            button(axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT?L2:R2,e->caxis.value>16000,now);
    }else{
        unsigned n=e->cbutton.button;
        if(n<sizeof map/sizeof *map)button(map[n],e->type==SDL_CONTROLLERBUTTONDOWN,now);
    }
}
