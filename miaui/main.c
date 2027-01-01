// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#include <fcntl.h>
#ifdef GARLIC
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <sound/asound.h>
#elif defined(GARLIC2)
#include <sys/ioctl.h>
#include <sound/asound.h>
#include <SDL/SDL.h>
#elif defined(ONION)
#include <SDL/SDL.h>
#else
#include <SDL2/SDL.h>
#endif
#include <errno.h>
#include <assert.h>
#define LS_MIAUI
#include "../sim/entry.c"

typedef struct { uint32_t mode, seed; LS_Book book; } Profile;
static int storage_error;
static uint32_t saved_revision;
static void resume_profile(void){
    Profile p={0};
    FILE *f=fopen("profile.bin","rb");
    if(f){
        storage_error=fread(&p,1,sizeof p,f)!=sizeof p||fgetc(f)!=EOF||ferror(f)||
            !ls_valid_mode(p.mode)||!ls_has_title(ls_mode_title(p.mode));
        fclose(f);
    }else storage_error=errno!=ENOENT;
    if(!f||storage_error){
        p.mode=ls_mode(0,ls_default[0],LS_ROAM,1);
        p.seed=(uint32_t)time(NULL);
    }
    boot(p.seed,p.mode);
    if(f&&!storage_error&&!ls_restore_book(&p.book))storage_error=1;
    saved_revision=ls.v.revision;
}
static void save_profile(void){
    if(storage_error)return; // Never replace a damaged or newer profile.
    Profile p={.mode=status(20),.seed=ls.v.now.seed};
    ls_copy_book(&p.book);
    FILE *f=fopen("profile.tmp","wb");
    if(!f){storage_error=1;return;}
    int ok=fwrite(&p,1,sizeof p,f)==sizeof p&&!fflush(f)&&!fsync(fileno(f));
    if(fclose(f)||!ok||rename("profile.tmp","profile.bin"))storage_error=1;
    saved_revision=ls.v.revision;
}
#include "pad.h"
#include "panel.h"
#if defined(MIAUI_TEST) || defined(VARIANT_TEST)
#include "language-test.h"
#endif

static void lost_focus(void){
#if defined(PORTMASTER) || defined(ONION) || defined(GARLIC2)
    select_pending=0;
#endif
    release_keys();menu_tap=0;memset(held,0,sizeof held);
    if(view==SHARE){tap(L_ARP);view=previous_view;}
    if(ls.v.play)tap(L_PLAY);
}
static void stereo_block(int16_t samples[256]){
    int32_t *block=process_audio();
    for(int i=0;i<256;i++)samples[i]=ls_bound(block[i]*2/3,-32768,32767);
}

#ifdef GARLIC
#include "garlic.h"
#elif defined(GARLIC2)
#include "native.h"
#include "garlic2.h"
#elif defined(ONION)
#include "onion.h"
#else
#ifdef PORTMASTER
#include "native.h"
#include "controller.h"
#else
#include "power.h"
#endif
static void event(const SDL_Event *e,uint32_t now){
    static const SDL_Keycode bindings[BUTTONS]={
        SDLK_SPACE,SDLK_ESCAPE,SDLK_x,SDLK_y,SDLK_q,SDLK_e,SDLK_z,SDLK_c,
        SDLK_TAB,SDLK_RETURN,SDLK_m,0,0,SDLK_UP,SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT};
    switch(e->type){
    case SDL_QUIT: quitting=1;break;
#ifdef PORTMASTER
    case SDL_CONTROLLERBUTTONDOWN:case SDL_CONTROLLERBUTTONUP:case SDL_CONTROLLERAXISMOTION:
        if(layout==MAPPED)controller_event(e,now);
        break;
    case SDL_JOYBUTTONDOWN:case SDL_JOYBUTTONUP:case SDL_JOYHATMOTION:case SDL_JOYAXISMOTION:
        native_event(e,now);break;
    case SDL_JOYDEVICEREMOVED:if(layout!=MAPPED)lost_focus();break;
    case SDL_CONTROLLERDEVICEREMOVED:lost_focus();break;
#else
    case SDL_JOYBUTTONDOWN:case SDL_JOYBUTTONUP:
        button(e->jbutton.button,e->type==SDL_JOYBUTTONDOWN,now);break;
#endif
    case SDL_KEYDOWN:case SDL_KEYUP:
        if(e->key.repeat)break;
        for(int i=0;i<BUTTONS;i++)if(bindings[i]&&bindings[i]==e->key.keysym.sym)
            button(i,e->type==SDL_KEYDOWN,now);
        break;
    case SDL_APP_WILLENTERBACKGROUND:lost_focus();save_profile();break;
    case SDL_WINDOWEVENT:
        if(e->window.event!=SDL_WINDOWEVENT_FOCUS_LOST)break;
        // Drop unfinished holds without triggering save or regenerate.
        lost_focus();
        break;
    }
}
// Only completed stereo blocks cross to SDL. All player state has one owner.
static int refill(SDL_AudioDeviceID device){
    int16_t samples[256];
    for(unsigned n=SDL_GetQueuedAudioSize(device);n<1536*4;n+=sizeof samples){
        stereo_block(samples);
        if(SDL_QueueAudio(device,samples,sizeof samples)<0)return -1;
    }
    return 0;
}
#if defined(MIAUI_TEST)
#include "test.h"
#elif defined(VARIANT_TEST)
// Shared cross-target checks below.
#else
int main(void){
    int result=1;
    SDL_Window *window=NULL;
    SDL_Renderer *renderer=NULL;
    SDL_Texture *texture=NULL;
#ifdef PORTMASTER
    SDL_GameController *pad=NULL;
    SDL_Joystick *raw=NULL;
    const char *profile=getenv("LIUSHANG_PAD");
    if(profile&&!strcmp(profile,"h700"))layout=H700;
    if(profile&&!strcmp(profile,"trimui"))layout=TRIMUI;
    const unsigned subsystem=layout==MAPPED?SDL_INIT_GAMECONTROLLER:SDL_INIT_JOYSTICK;
    const unsigned flags=SDL_WINDOW_FULLSCREEN_DESKTOP;
#else
    SDL_Joystick *pad=NULL;
    const unsigned subsystem=SDL_INIT_JOYSTICK, flags=0;
#endif
    SDL_AudioDeviceID audio=0;
    SDL_AudioSpec spec={.freq=FS,.format=AUDIO_S16SYS,.channels=2,.samples=512};
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|subsystem)<0)goto done;
    SDL_ShowCursor(SDL_DISABLE);
    window=SDL_CreateWindow("LiuShang",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,flags);
    if(!window)goto done;
    renderer=SDL_CreateRenderer(window,-1,0);
    if(!renderer)goto done;
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,640,480);
    if(!texture)goto done;
#ifdef PORTMASTER
    if(SDL_RenderSetLogicalSize(renderer,640,480)<0)goto done;
    if(layout==MAPPED){
        for(int i=0;i<SDL_NumJoysticks()&&!pad;i++)
            if(SDL_IsGameController(i))pad=SDL_GameControllerOpen(i);
        if(!pad){SDL_SetError("No mapped PortMaster controller");goto done;}
    }else{
        for(int i=0;i<SDL_NumJoysticks()&&!raw;i++){
            raw=SDL_JoystickOpen(i);
            if(raw&&SDL_JoystickNumButtons(raw)<9){SDL_JoystickClose(raw);raw=NULL;}
        }
        if(!raw){SDL_SetError("No handheld joystick");goto done;}
        if(layout==H700&&!SDL_JoystickNumHats(raw))layout=H700_BUTTONS;
    }
#else
    for(int i=0;i<SDL_NumJoysticks()&&!pad;i++){
        const char *name=SDL_JoystickNameForIndex(i);
        if(name&&strstr(name,"RG35XX"))pad=SDL_JoystickOpen(i);
    }
    if(!pad&&SDL_NumJoysticks())pad=SDL_JoystickOpen(0);
#endif
    audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    if(!audio)goto done;
    resume_profile();
    SDL_PauseAudioDevice(audio,0);
    uint32_t last=SDL_GetTicks()-50;
    while(!quitting){
        uint32_t now=SDL_GetTicks();
        SDL_Event e;
        while(!quitting&&SDL_PollEvent(&e)){
#ifndef PORTMASTER
            if(power_release(&e)){
                sleep_until_power(audio,renderer);
                now=SDL_GetTicks();
                last=now-50;
                continue;
            }
#endif
            event(&e,now);
        }
        if(quitting)break;
        if(refill(audio)<0)goto done;
        update_controls(now);
        if(saved_revision!=ls.v.revision)save_profile();
        if(now-last>=50){
            last=now;panel();
            if(SDL_UpdateTexture(texture,NULL,frame,sizeof frame[0])<0||
               SDL_RenderCopy(renderer,texture,NULL,NULL)<0)goto done;
            SDL_RenderPresent(renderer);
        }
        SDL_Delay(3);
    }
    save_profile();result=0;
done:
    if(result)fprintf(stderr,"LiuShang: %s\n",SDL_GetError());
    if(audio)SDL_CloseAudioDevice(audio);
#ifdef PORTMASTER
    if(pad)SDL_GameControllerClose(pad);
    if(raw)SDL_JoystickClose(raw);
#else
    if(pad)SDL_JoystickClose(pad);
#endif
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
#endif
#endif
#ifdef VARIANT_TEST
#include "variant-test.h"
#endif
