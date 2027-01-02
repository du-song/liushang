// SPDX-License-Identifier: AGPL-3.0-only
// Run the same controls and percussion renderer with host DSP and no GPIO.
#include <assert.h>
#include "../generator/engine.c"
#undef BOARD_SMK37
#define BOARD_SMK37 1
#define ls_key key
#define ls_volume volume
#define ls_space space
#define ls_gesture gesture
#define ls_stop stop
#define ls_patch patch
#include "../firmware/river.c"
#include "../firmware/space_bus.h"
enum { SMK_BTN_KNOB_BANK, SMK_BTN_FADER_BANK, SMK_BTN_LEFT, SMK_BTN_RIGHT };
static int lamps[16][3];
static void padled_set(int i,int r,int g,int b){
    lamps[i][0]=r;lamps[i][1]=g;lamps[i][2]=b;
}
static void padled_flush(void){}
#include "../firmware/elite.h"
#ifdef LS_PREVIEW
#include "../firmware/screen.c"
static void preview(void){
    uint16_t pixels[240*240];
    for(int en=0;en<2;en++)for(int page=0;page<2;page++){
        ls.v.english=en; ls.v.page=L_HELP; ls.v.padGuide=page;
        for(int y=0;y<240;y+=16)ls_draw(&ls.v,&ls.v.now,y,pixels+240*y,0);
        char path[64];
        snprintf(path,sizeof path,".build/guide-%d-%d.rgb",en,page);
        FILE *f=fopen(path,"wb");
        assert(f&&fwrite(pixels,sizeof pixels,1,f)==1);
        fclose(f);
    }
}
#endif
static void tap(int b){ls_button(b,1);ls_button(b,0);}
static uint8_t velocities[16];
static void pads(int bits){ls_elite_pads(bits,velocities,CTL);}
static void hit(int i){pads(1<<i);pads(0);}
static void keys_and_guide(void){
    ls_init(17,0);
    for(int oct=-1;oct<=1;oct++){
        ls.v.oct=oct;
        for(int k=0;k<37;k++){
            ls_elite_key(k,1,k+41);
            assert(ls.live==48+k+12*oct&&ls.v.whites==(1ULL<<k));
            assert(ls.heldVelocity[k]==k+41);
            assert(!ls.v.now.muted&&!ls.v.chapter&&!ls.brushHeld);
            ls_elite_key(k,0,0);
            assert(!ls.live&&!ls.v.whites);
        }
    }
    ls.v.oct=0;
    ls_elite_key(1,1,36);ls_elite_key(36,1,92);
    tap(L_UP);ls_elite_key(36,0,0);
    assert(ls.live==49&&ls.v.whites==2);
    ls_elite_key(1,0,0);
    for(int cycle=0;cycle<3;cycle++){
        tap(L_HOME);assert(ls.v.page==L_ART);
        tap(L_HOME);assert(ls.v.page==L_HELP&&!ls.v.padGuide);
        tap(L_HOME);assert(ls.v.page==L_HELP&&ls.v.padGuide);
    }
    int en=ls.v.english;
    ls_button(L_HOME,1);ls_tick(LS_MS(720));ls_button(L_HOME,0);
    assert(ls.v.english!=en&&ls.v.page==L_HELP&&ls.v.padGuide);
    ls_elite_key(32,1,73);assert(ls.live&&ls.v.page==L_NORMAL);
    ls_elite_key(32,0,0);
    puts("37 chromatic keys, velocity, octave changes and both guide pages OK");
}
static void controls(void){
    ls_init(17,0);
    for(int i=0;i<5;i++){hit(i);assert(ls.v.bar==ls_cut[i]);}
    for(int i=0;i<3;i++){hit(5+i);assert(ls.v.now.palette==i);}
    ls.v.now.parts=4;
    for(int i=0;i<4;i++){hit(8+i);assert(ls.v.now.muted==(1<<(i+1))-1);}
    ls_elite_lamps(&ls.v,0,0);
    assert(lamps[8][0]>0&&!lamps[8][1]);
    hit(12);assert(!ls.v.now.muted);
    int reply=ls.v.now.answer,ambient=ls.v.now.ambient;
    hit(13);hit(14);assert(ls.v.now.answer!=reply&&ls.v.now.ambient!=ambient);
    pads(1<<15);assert(ls.brushHeld);
    ls_elite_switch(SMK_BTN_RIGHT);pads(1<<15);assert(!ls.brushHeld&&!ls_accent);
    pads(0);ls_elite_switch(SMK_BTN_LEFT);
    tap(L_PLAY);hit(2);assert(ls.v.queuedBar==ls_cut[2]);
    hit(2);assert(ls.v.queuedBar==-1);
    tap(L_PLAY);
    ls.v.page=L_BOOK;hit(8);assert(!ls.v.now.muted);
    ls.v.page=L_NORMAL;
    ls_elite_switch(SMK_BTN_KNOB_BANK);assert(ls.v.page==L_PATCH);
    ls_elite_switch(SMK_BTN_KNOB_BANK);assert(ls.v.page==L_NORMAL);
    puts("Section scheduling, style, mute lights, reply, ambience and strum OK");
}
static void drums(void){
    ls_init(17,0);
    LS_Take take=ls.v.now;
    ls_elite_switch(SMK_BTN_RIGHT);
    memset(velocities,87,sizeof velocities);
    ls_elite_key(1,1,63);
    for(int i=0;i<15;i++){
        if(i==7)continue;
        hit(i);
        int peak=0;
        for(int j=0;j<80;j++){
            memset(mix_l,0,sizeof mix_l);memset(mix_r,0,sizeof mix_r);
            ls_drum_mix(CTL);
            for(int k=0;k<CTL;k++){
                assert(mix_l[k]==mix_r[k]);
                if(abs(mix_l[k])>peak)peak=abs(mix_l[k]);
            }
        }
        assert(peak>5);
        hit(7);ls_drum_mix(CTL);
        assert(!ls_drums[0].left&&!ls_drums[1].left);
    }
    pads(0x8000|(1<<13));
    assert(ls_drums[0].note.vel==127);
    for(int i=0;i<500;i++){pads(1<<13);ls_drum_mix(CTL);}
    assert(ls_drums[1].note.vel==87);
    ls_elite_switch(SMK_BTN_LEFT);pads(1<<13);pads(0);
    assert(!ls_rolls&&ls.live==49&&ls.v.whites==2);
    assert(!memcmp(&take,&ls.v.now,sizeof take));
    puts("12 kit sounds, accent, rolls, stop and independent melody OK");
}
static void faders(void){
    ls_init(17,0);
    uint8_t x[4]={0};
    for(int i=0;i<4;i++)ls.v.now.fx[i]=4;
    assert(!ls_elite_faders(x,1));
    for(int i=0;i<4;i++){
        x[i]=31;ls_elite_faders(x,1);assert(ls.v.faderPickup&&ls.v.now.fx[i]==4);
        x[i]=70;ls_elite_faders(x,1);assert(!ls.v.faderPickup);
        x[i]=127;ls_elite_faders(x,1);assert(ls.v.now.fx[i]==7);
        x[i]=0;ls_elite_faders(x,1);assert(ls.v.now.fx[i]==1);
    }
    ls_elite_switch(SMK_BTN_FADER_BANK);
    ls.v.now.level[0]=96;
    x[0]=110;ls_elite_faders(x,1);assert(ls.v.now.level[0]==96);
    x[0]=108;ls_elite_faders(x,1);assert(ls.v.now.level[0]==96);
    x[0]=90;ls_elite_faders(x,1);assert(ls.v.now.level[0]==90);
    ls.v.now.level[0]=60;
    x[0]=99;ls_elite_faders(x,1);assert(ls.v.now.level[0]==60);
    ls.v.page=L_SHARE;x[0]=10;ls_elite_faders(x,1);assert(ls.v.now.level[0]==60);
    puts("Fader pickup, bank switching and external edits OK");
}
int main(void){
    start();keys_and_guide();controls();drums();faders();
#ifdef LS_PREVIEW
    preview();
#endif
    return 0;
}
