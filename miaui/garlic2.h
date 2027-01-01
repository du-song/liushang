// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// GarlicOS 2 on H700 ships patched SDL 1.2 fbcon and tinyalsa. Use the
// PCM interface directly as SDL is built without alsa-lib.
#include "pcm.h"
#ifndef VARIANT_TEST
int main(void){
    int result=1,audio=-1;
    SDL_Surface *canvas=NULL;
    SDL_Joystick *pad=NULL;
    layout=GARLIC_PAD;
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK)<0)goto done;
    SDL_ShowCursor(SDL_DISABLE);
    SDL_Surface *video=SDL_SetVideoMode(640,480,32,SDL_HWSURFACE);
    if(!video)video=SDL_SetVideoMode(640,480,32,SDL_SWSURFACE);
    if(!video)goto done;
    canvas=SDL_CreateRGBSurfaceFrom(frame,640,480,16,1280,0xf800,0x07e0,0x001f,0);
    pad=SDL_JoystickOpen(0);
    if(!canvas||!pad)goto done;
    audio=open("/dev/snd/pcmC0D0p",O_WRONLY);
    if(audio<0||!configure_audio(audio)){perror("ALSA");goto done;}
    resume_profile();
    uint32_t last=SDL_GetTicks()-50;
    while(!quitting){
        uint32_t now=SDL_GetTicks();
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)quitting=1;
            if(e.type==SDL_ACTIVEEVENT&&!e.active.gain)lost_focus();
            native_event(&e,now);
        }
        update_controls(now);
        if(!play_block(audio)){perror("PCM");goto done;}
        if(saved_revision!=ls.v.revision)save_profile();
        if(now-last>=50){
            last=now;panel();
            if(SDL_BlitSurface(canvas,NULL,video,NULL)<0||SDL_Flip(video)<0)goto done;
        }
    }
    save_profile();result=0;
done:
    if(result)fprintf(stderr,"LiuShang: %s\n",SDL_GetError());
    if(audio>=0)close(audio);
    if(pad)SDL_JoystickClose(pad);
    if(canvas)SDL_FreeSurface(canvas);
    SDL_Quit();
    return result;
}
#endif
