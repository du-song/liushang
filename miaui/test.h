// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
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
    assert(SDL_Init(SDL_INIT_AUDIO|SDL_INIT_EVENTS)==0);
    SDL_AudioSpec spec={.freq=FS,.format=AUDIO_S16SYS,.channels=2,.samples=512};
    SDL_AudioDeviceID audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    assert(audio);
    test_language();
    boot(12345,ls_mode(0,0,LS_ROAM,0));
    capture("listen.bmp");
    press(MENU);press(DOWN);press(DOWN);press(DOWN);press(A);press(B);
    assert(view==LISTEN&&ls.v.english);
    ls.v.english=0;resume_profile();assert(ls.v.english);
    capture("listen-en.bmp");
    press(A);assert(ls.v.play);
    assert(refill(audio)==0&&SDL_GetQueuedAudioSize(audio)>0);
    int sound=0;
    for(int i=0;i<175;i++){
        int32_t *block=process_audio();
        for(int j=0;j<256;j++)sound|=block[j];
    }
    assert(sound);
    // Sleep mid-note with a queued button press. Only the second Power
    // release may wake the app. It must not resume playback or open a menu.
    press(B);button(LEFT,1,0);assert(ls.v.whites);
    FILE *light=fopen(BACKLIGHT,"w");assert(light);fputs("0",light);fclose(light);
    assert(blank_backlight());assert(!blank_backlight());assert(set_blank('0'));
    SDL_Event e={.type=SDL_KEYDOWN};e.key.keysym.scancode=SDL_SCANCODE_POWER;
    assert(!power_release(&e));
    e.type=SDL_KEYUP;assert(power_release(&e));
    SDL_Event noise={.type=SDL_JOYBUTTONDOWN};noise.jbutton.button=B;
    assert(SDL_PushEvent(&noise)==1&&SDL_PushEvent(&e)==1);
    sleep_until_power(audio,NULL);
    assert(!ls.v.play&&!ls.v.whites&&!held[LEFT]&&view==LIVE&&!quitting);
    assert(!SDL_GetQueuedAudioSize(audio)&&!storage_error);
    light=fopen(BACKLIGHT,"r");assert(light&&fgetc(light)=='0');fclose(light);
    press(B);press(A);assert(ls.v.play);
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
    press(START);assert(view==OPTIONS&&ls.v.english);
    press(DOWN);capture("exit-en.bmp");press(A);assert(quitting);
    quitting=0;e.type=SDL_QUIT;assert(SDL_PushEvent(&e)==1);
    sleep_until_power(audio,NULL);assert(quitting);
    light=fopen(BACKLIGHT,"r");assert(light&&fgetc(light)=='0');fclose(light);
    SDL_CloseAudioDevice(audio);SDL_Quit();
    puts("ARM audio, controls, profile, QR, sleep, wake and OS exit passed");
}
