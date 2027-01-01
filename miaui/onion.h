// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// OnionOS exposes the Mini buttons as SDL 1.2 keyboard events.
static int onion_key(SDLKey keycode){
    static const SDLKey map[BUTTONS]={
        SDLK_SPACE,SDLK_LCTRL,SDLK_LSHIFT,SDLK_LALT,SDLK_e,SDLK_t,SDLK_TAB,SDLK_BACKSPACE,
        SDLK_RCTRL,SDLK_RETURN,SDLK_ESCAPE,0,0,SDLK_UP,SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT};
    for(int i=0;i<BUTTONS;i++)if(keycode&&map[i]==keycode)return i;
    return -1;
}
// SDL 1.2 has no queue API. Share only finished PCM with its callback.
static uint8_t ring[8192];
static unsigned read_pos,available;
static void consume(void *unused,Uint8 *out,int size){
    (void)unused;
    while(size>0&&available){
        unsigned n=sizeof ring-read_pos;
        if(n>available)n=available;
        if(n>(unsigned)size)n=size;
        memcpy(out,ring+read_pos,n);
        read_pos=(read_pos+n)%sizeof ring;
        available-=n;out+=n;size-=n;
    }
    if(size)memset(out,0,size);
}
static void fill_ring(void){
    int16_t samples[256];
    SDL_LockAudio();
    unsigned n=available;
    SDL_UnlockAudio();
    while(n<6144){
        stereo_block(samples);
        SDL_LockAudio();
        // The write position advances in whole blocks even for partial reads.
        memcpy(ring+(read_pos+available)%sizeof ring,samples,sizeof samples);
        available+=sizeof samples;
        n+=sizeof samples;
        SDL_UnlockAudio();
    }
}
#ifndef VARIANT_TEST
int main(void){
    SDL_AudioSpec spec={.freq=FS,.format=AUDIO_S16SYS,.channels=2,.samples=512,.callback=consume};
    int result=1;
    SDL_Surface *canvas=NULL;
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)<0)goto done;
    SDL_ShowCursor(SDL_DISABLE);
    SDL_Surface *video=SDL_SetVideoMode(640,480,32,SDL_HWSURFACE);
    if(!video)goto done;
    canvas=SDL_CreateRGBSurfaceFrom(frame,640,480,16,1280,0xf800,0x07e0,0x001f,0);
    if(!canvas||SDL_OpenAudio(&spec,NULL)<0)goto done;
    resume_profile();fill_ring();SDL_PauseAudio(0);
    uint32_t last=SDL_GetTicks()-50;
    while(!quitting){
        uint32_t now=SDL_GetTicks();
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)quitting=1;
            if(e.type==SDL_ACTIVEEVENT&&!e.active.gain)lost_focus();
            if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP)
                button(onion_key(e.key.keysym.sym),e.type==SDL_KEYDOWN,now);
        }
        fill_ring();update_controls(now);
        if(saved_revision!=ls.v.revision)save_profile();
        if(now-last>=50){
            last=now;panel();
            if(SDL_BlitSurface(canvas,NULL,video,NULL)<0||SDL_Flip(video)<0)goto done;
        }
        SDL_Delay(3);
    }
    save_profile();result=0;
done:
    if(result)fprintf(stderr,"LiuShang: %s\n",SDL_GetError());
    SDL_CloseAudio();
    if(canvas)SDL_FreeSurface(canvas);
    SDL_Quit();
    return result;
}
#endif
