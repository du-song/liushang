// SPDX-License-Identifier: AGPL-3.0-only
// Exercise the FM-1 scheduler at each sixteenth, independent of its DSP.
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>

static int key[4],attack[4],control[4][4];
static void ls_key(int t,int k,int v){
    assert(0<=t&&t<4&&k>0&&k<128&&v>=0&&v<=127);
    if(v){key[t]=k;attack[t]=v;}
    else if(key[t]==k)key[t]=0;
}
static void ls_stop(int t){key[t]=0;}
static void ls_gesture(int t,int n,int v){
    assert(t>=0&&t<4&&n>=0&&n<4&&v>=0&&v<=127);
    control[t][n]=v;
}
static void ls_volume(int t,int v){(void)t;(void)v;}
static void ls_patch(int t,int z,int pan){(void)z;(void)pan;ls_stop(t);}
static void ls_space(int amount,int scene,int level){(void)amount;(void)scene;(void)level;}
#include "../firmware/river.c"

static void begin(int title,int palette,uint32_t seed){
    ls_init(seed,ls_mode(title,palette,0));
    ls_button(L_PLAY,1);
    ls_button(L_PLAY,0);
}
static void advance(void){
    memset(attack,0,sizeof attack);
    ls_grid();
}
static uint32_t check(int title,int palette,uint32_t seed,int density){
    begin(title,palette,seed);
    LS_View *v=&ls.v;
    if(density>=0)v->now.knob[1]=v->now.knob[2]=v->now.knob[3]=density;
    uint32_t digest=0;
    int changes=0,last=0,steps=0,attacks=0,beats=0,mask=0;
    unsigned char patterns[256]={0};int different=0;
    while(v->play){
        advance();
        if(!v->play)break;
        assert(++steps<2000&&v->lead<v->now.parts);
        if(!v->step){changes+=v->bar&&last!=v->lead;last=v->lead;}
        for(int t=0;t<4;t++){
            if(t>=v->now.parts)assert(!key[t]);
            if(!density&&t!=v->lead)assert(!key[t]);
            digest=digest*33u+key[t]+128u*attack[t];
        }
        if(palette==1&&density&&title==9){
            assert(v->lead!=1);
            assert(key[1]==(v->bar<28?41:0));
            attacks+=!!attack[1];
        }
        if(palette==2&&title==7&&density<0){
            if(attack[3])mask|=1<<(beats%8);
            if(++beats%8==0){
                if(v->bar>=4&&v->bar<=22&&(mask&1)&&!patterns[mask]){
                    patterns[mask]=1;different++;
                }
                mask=0;
            }
        }
    }
    assert(v->done&&v->bar==29&&ls.random==seed);
    for(int t=0;t<4;t++)assert(!key[t]);
    if(palette==0&&title==0)assert(changes<=18);
    if(palette==1&&density&&title==9)assert(attacks==1);
    if(palette==2&&title==7&&density<0)assert(different>=3);
    return digest;
}
static void pedal_controls(void){
    begin(9,1,123);
    advance();assert(key[1]==41);
    ls_button(L_LFO,1);advance();assert(!key[1]);
    ls_button(L_LFO,0);advance();assert(key[1]==41);
    ls_mute(1);advance();assert(!key[1]);
    ls_mute(1);advance();assert(key[1]==41);
    ls_turn(4,-64);advance();assert(!key[1]);
    ls_turn(4,40);advance();assert(key[1]==41);
    ls_turn(6,-64);advance();advance();assert(!control[1][3]&&!control[1][1]);
    ls_button(L_GLO,1);ls_turn(4,-1);ls_button(L_GLO,0);
    assert(!key[1]&&ls.v.now.patch[1]==20);
    int gaps=0;
    for(int j=0;j<130;j++){
        advance();gaps+=!key[1];
        if(!key[1]){advance();assert(key[1]==41);}
    }
    assert(gaps>=3&&gaps<=7);
    ls_button(L_ENV,1);ls_button(L_ENV,1);advance();
    assert(ls.v.now.parts==1&&!key[1]);
    ls_button(L_PLAY,1);assert(!ls.v.play&&!key[1]);
}
int main(void){
    for(int id=0;id<=10;id++)for(int p=0;p<3;p++)for(unsigned i=0;i<8;i++){
        uint32_t seed=0x534f4e47u+i*8831u;
        uint32_t first=check(id,p,seed,-1);
        assert(first==check(id,p,seed,-1));
        check(id,p,seed,0);
        check(id,p,seed,100);
    }
    pedal_controls();
    puts("Arrangement OK: 264 takes, repeats, control extremes, drone releases");
}
