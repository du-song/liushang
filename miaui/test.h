// SPDX-License-Identifier: AGPL-3.0-only
static void press(int id){
    SDL_Event e={.type=SDL_JOYBUTTONDOWN};
    e.jbutton.button=id;
    event(&e,0);
    e.type=SDL_JOYBUTTONUP;
    event(&e,10);
    update_controls(10);
}
static void capture(const char *path){
    panel();
    SDL_Surface *screen=SDL_CreateRGBSurfaceFrom(frame,640,480,16,1280,0xf800,0x07e0,0x001f,0);
    assert(screen&&SDL_SaveBMP(screen,path)==0);
    SDL_FreeSurface(screen);
}
int main(void){
    assert(SDL_Init(SDL_INIT_AUDIO)==0);
    SDL_AudioSpec spec={.freq=FS,.format=AUDIO_S16SYS,.channels=2,.samples=512};
    SDL_AudioDeviceID audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    assert(audio);
    boot(12345,ls_mode(0,0,LS_ROAM,0));
    capture("listen.bmp");
    press(A);assert(ls.v.play);
    assert(refill(audio)==0&&SDL_GetQueuedAudioSize(audio)>0);
    int sound=0;
    for(int i=0;i<175;i++){
        int32_t *block=process_audio();
        for(int j=0;j<256;j++)sound|=block[j];
    }
    assert(sound);
    press(RIGHT);assert(ls.v.queuedId==1);
    press(A);assert(!ls.v.play&&ls.v.now.id==1);
    press(R1);press(X);
    press(B);assert(view==LIVE);
    button(LEFT,1,0);button(A,1,0);assert(ls.v.whites);
    capture("live.bmp");
    press(B);assert(!ls.v.whites);
    button(LEFT,0,0);button(A,0,0);
    press(Y);press(DOWN);
    int knob=ls.v.now.knob[1];
    press(knob<95?RIGHT:LEFT);assert(knob!=ls.v.now.knob[1]);
    press(R1);press(R1);assert(ls.v.page==L_PATCH);
    capture("edit.bmp");
    press(B);press(SELECT);assert(view==BOOK);
    press(A);assert(view==LISTEN&&ls.v.slots==1);
    save_profile();assert(!storage_error);
    resume_profile();assert(ls.v.slots==1&&ls.v.now.id==1);
    press(RIGHT);press(SELECT);press(LEFT);
    press(A);assert(ls.v.confirm);
    capture("book.bmp");
    button(A,1,0);advance(FS);update_controls(1000);button(A,0,1001);
    assert(view==LISTEN&&ls.v.now.id==1&&ls.v.revision==0);
    button(MENU,1,0);press(VOL_UP);button(MENU,0,1);assert(view==LISTEN);
    press(MENU);press(UP);press(UP);press(A);
    capture("share.bmp");assert(view==SHARE&&strlen(share_url())>32);
    press(B);press(DOWN);press(A);assert(quitting);
    SDL_CloseAudioDevice(audio);SDL_Quit();
    puts("ARM audio, controls, profile, QR and exit passed");
}
