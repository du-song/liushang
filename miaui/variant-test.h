// SPDX-License-Identifier: AGPL-3.0-only
#ifdef NDEBUG
#error Cross-target tests need assertions
#endif
int main(void){
    boot(12345,ls_mode(0,0,LS_ROAM,0));
#ifdef ONION
    assert(onion_key(SDLK_LCTRL)==B&&onion_key(SDLK_BACKSPACE)==R2);
    button(onion_key(SDLK_SPACE),1,0);button(A,0,1);
    Uint8 out[512];
    available=300;read_pos=sizeof ring-100;
    memset(ring,1,sizeof ring);
    consume(NULL,out,512);
    assert(!available&&read_pos==200&&out[299]==1&&!out[300]);
#else
    SDL_Event e={.type=SDL_CONTROLLERBUTTONDOWN};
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
    assert(ls.v.play);
    int16_t samples[256];int sound=0;
    for(int n=0;n<100;n++){
        stereo_block(samples);
        for(int i=0;i<256;i++)sound|=samples[i];
    }
    assert(sound);
    button(SELECT,1,10);button(SELECT,0,12);
    assert(view==BOOK);
    button(SELECT,1,100);update_controls(802);button(SELECT,0,803);
    assert(view==OPTIONS);
    panel();assert(frame[20][500]&&frame[200][300]);
    lost_focus();assert(!ls.v.play);
    puts("Mapped controls, stereo, menu hold and render OK");
}
