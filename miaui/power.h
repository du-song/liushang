// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// MiaUI src/common/api.c PWR_fauxSleep: screen off, wake on Power release.
// Keep keymon running so the system's emergency power shortcut still works.
#ifdef MIAUI_TEST
#define BACKLIGHT "test-backlight"
#elif defined(MIAUI_DEVICE)
#define BACKLIGHT "/sys/class/backlight/backlight.2/bl_power"
#endif

static int power_release(const SDL_Event *e){
    return e->type==SDL_KEYUP&&!e->key.repeat&&
        (e->key.keysym.scancode==SDL_SCANCODE_POWER||e->key.keysym.sym==SDLK_POWER);
}
#ifdef BACKLIGHT
static int set_blank(char value){
    int fd=open(BACKLIGHT,O_WRONLY);
    if(fd<0)return 0;
    int ok=write(fd,&value,1)==1;
    close(fd);
    return ok;
}
static int blank_backlight(void){
    // Leave an already dark panel alone, e.g. when HDMI is in use.
    char value;
    int fd=open(BACKLIGHT,O_RDONLY);
    if(fd<0)return 0;
    int on=read(fd,&value,1)==1&&value=='0';
    close(fd);
    return on&&set_blank('4');
}
#endif
static void sleep_until_power(SDL_AudioDeviceID audio,SDL_Renderer *renderer){
    SDL_PauseAudioDevice(audio,1);
    SDL_ClearQueuedAudio(audio);
    lost_focus();
    save_profile();
    if(renderer){
        SDL_SetRenderDrawColor(renderer,0,0,0,255);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }
#ifdef BACKLIGHT
    int restore=blank_backlight();
#endif
    while(!quitting){
        SDL_Event e;
        if(!SDL_WaitEventTimeout(&e,200))continue;
        if(e.type==SDL_QUIT)quitting=1;
        if(power_release(&e))break;
    }
#ifdef BACKLIGHT
    if(restore&&!set_blank('0'))perror("Restore backlight");
#endif
    idle_frames=0;
    if(!quitting)SDL_PauseAudioDevice(audio,0);
}
