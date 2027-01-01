// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#ifdef NDEBUG
#error Cross-target tests need assertions
#endif
int main(void){
    test_language();
    boot(12345,ls_mode(0,0,LS_ROAM,1));
#ifdef GARLIC
    struct fb_var_screeninfo v={.xres=640,.yres=480,.yoffset=960,.bits_per_pixel=16,
        .red.offset=11,.green.offset=5};
    struct fb_fix_screeninfo f={.line_length=1280,.smem_len=1280*1440};
    assert(valid_screen(&v,&f));v.yoffset++;assert(!valid_screen(&v,&f));
    garlic_event((PadEvent){.type=EV_ABS,.code=ABS_HAT0X,.value=-1},0);assert(held[LEFT]);
    garlic_event((PadEvent){.type=EV_ABS,.code=ABS_HAT0X},1);assert(!held[LEFT]);
    garlic_event((PadEvent){.type=EV_ABS,.code=ABS_RZ,.value=255},1);assert(held[R2]);
    garlic_event((PadEvent){.type=EV_ABS,.code=ABS_RZ},1);assert(!held[R2]);
    garlic_event((PadEvent){.type=EV_KEY,.code=0x130,.value=1},2);
    garlic_event((PadEvent){.type=EV_KEY,.code=0x130},3);
#elif defined(ONION)
    assert(onion_key(SDLK_LCTRL)==B&&onion_key(SDLK_BACKSPACE)==R2);
    button(onion_key(SDLK_SPACE),1,0);button(A,0,1);
    Uint8 out[512];
    available=300;read_pos=sizeof ring-100;
    memset(ring,1,sizeof ring);
    consume(NULL,out,512);
    assert(!available&&read_pos==200&&out[299]==1&&!out[300]);
#else
    SDL_Event e={.type=SDL_JOYHATMOTION};
    layout=GARLIC_PAD;
    e.jhat.hat=0;e.jhat.value=SDL_HAT_LEFT;native_event(&e,0);assert(held[LEFT]);
    e.jhat.value=0;native_event(&e,0);assert(!held[LEFT]);
    e.type=SDL_JOYAXISMOTION;e.jaxis.axis=5;e.jaxis.value=30000;
    native_event(&e,0);assert(held[R2]);
    e.jaxis.value=0;native_event(&e,0);assert(!held[R2]);
#ifdef GARLIC2
    e.type=SDL_JOYBUTTONDOWN;e.jbutton.button=2;native_event(&e,0);
    e.type=SDL_JOYBUTTONUP;native_event(&e,1);
#else
    for(layout=H700;layout<=TRIMUI;layout++){
        e.type=SDL_JOYBUTTONDOWN;e.jbutton.button=layout==TRIMUI?1:0;
        native_event(&e,0);assert(held[A]);
        e.type=SDL_JOYBUTTONUP;native_event(&e,1);assert(!held[A]);
        tap(L_PLAY);
    }
    layout=MAPPED;
    e.type=SDL_CONTROLLERBUTTONDOWN;
#ifdef __x86_64__
    e.cbutton.button=SDL_CONTROLLER_BUTTON_A;
#else
    e.cbutton.button=SDL_CONTROLLER_BUTTON_B;
#endif
    controller_event(&e,0);e.type=SDL_CONTROLLERBUTTONUP;controller_event(&e,1);
    e.type=SDL_CONTROLLERAXISMOTION;e.caxis.axis=SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
    e.caxis.value=30000;controller_event(&e,2);assert(held[R2]);
    e.caxis.value=0;controller_event(&e,3);assert(!held[R2]);
#endif
#endif
    assert(ls.v.play);
    int16_t samples[256];int sound=0;
    for(int n=0;n<100;n++){
        stereo_block(samples);
        for(int i=0;i<256;i++)sound|=samples[i];
    }
    assert(sound);
    button(SELECT,1,10);button(SELECT,0,12);
    assert(view==BOOK);
#ifdef GARLIC
    garlic_event((PadEvent){.type=EV_KEY,.code=0x13c,.value=1},100);
    garlic_event((PadEvent){.type=EV_KEY,.code=0x13c},120);
#else
    button(SELECT,1,100);update_controls(802);button(SELECT,0,803);
#endif
    assert(view==OPTIONS);
    panel();assert(frame[20][500]&&frame[200][300]);
    lost_focus();assert(!ls.v.play);
    button(UP,1,900);button(UP,0,901);
    button(A,1,902);button(A,0,903);assert(quitting);
    puts("Mapped controls, stereo, menu, render and OS exit OK");
}
