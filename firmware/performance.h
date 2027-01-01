// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Permanent Liushang voice IDs, independent of SiZhu's preset order. Only
// the 22 selectable instruments can occur in a valid take. Time runs 0..128.
// Gain moves by a few mixer steps relative to the owner's fader. The other
// curve drives a physical control, never a model selector (Dizi/Ruan K4).
enum { LS_RUB=1, LS_ROLL, LS_REED, LS_STRIKE, LS_MOUTH, LS_THROAT };
typedef struct {
    uint8_t action,delay,amount,peak;
    int8_t attack,body,tail;
} LS_PlayerStyle;
static const LS_PlayerStyle ls_player_styles[LS_VOICES]={
    //    control   wait depth crest start body release
    [ 0]={LS_RUB,    29, 38, 28,   2,  1, -3}, // Zheng, press after the pluck
    [ 4]={LS_RUB,    45, 48, 47,   0,  2, -2}, // Qin, late left hand
    [ 5]={LS_ROLL,   13, 78, 38,   3,  0, -4}, // Pipa, nail before tremolo
    [ 6]={LS_RUB,    20, 24, 40,   1,  2, -4}, // Ruan
    [10]={LS_ROLL,   34, 37, 51,   0,  2, -3}, // Konghou
    [11]={LS_ROLL,    7, 52, 21,   3, -1, -3}, // Yangqin, early mallets
    [33]={LS_RUB,    32, 18, 25,   1,  0, -2}, // Bass rawap
    [ 1]={LS_RUB,    24, 57, 68,  -4,  4, -4}, // Erhu
    [15]={LS_RUB,    36, 44, 79,  -3,  3, -3}, // Zhonghu
    [39]={LS_RUB,    41, 32, 84,  -2,  2, -3}, // Morin khuur
    [ 2]={LS_RUB,    16, 30, 36,   1,  3, -6}, // Dizi, quick column of air
    [18]={LS_RUB,    49, 34, 73,  -5,  3, -7}, // Xiao
    [20]={LS_RUB,    55, 22, 86,  -4,  2, -5}, // Xun
    [22]={LS_REED,   30, 32, 58,  -2,  2, -2}, // Sheng, upper reeds
    [35]={LS_REED,   48, 18, 83,  -3,  1, -1}, // Bass sheng
    [41]={LS_REED,   18, 40, 43,  -1,  3, -3}, // Lusheng
    [52]={LS_MOUTH,   6, 35, 32,   2,  1, -5}, // Kouxian
    [53]={LS_THROAT, 32, 21, 74,  -2,  1, -2}, // Khoomei
    [12]={LS_STRIKE,  0, 22, 49,   0,  1, -1}, // Bronze bells
    [27]={LS_STRIKE,  0, 70, 27,   2,  0, -2}, // Large drum
    [42]={LS_STRIKE,  0, 94, 17,   3,  0, -4}, // Tanggu
    [29]={LS_STRIKE,  0, 52, 12,   1, -2, -5}  // Wooden fish
};
static int ls_player_control(const LS_PlayerStyle *p){
    return p->action==LS_ROLL?0:p->action==LS_REED?3:1;
}
static int ls_neutral(const LS_PlayerStyle *p){
    return p->action==LS_MOUTH?44:p->action==LS_THROAT?40:0;
}
static int ls_persistent(int t){
    return t==1&&ls.v.now.palette==1&&ls.v.now.patch[t]!=33;
}
static void ls_rest(int t){
    const LS_PlayerStyle *p=&ls_player_styles[ls.v.now.patch[t]];
    ls_volume(t,ls.v.now.level[t]);
    ls_gesture(t,ls_player_control(p),ls_neutral(p));
    if(ls_persistent(t)){
        if(p->action==LS_REED)ls_gesture(t,1,0);
        if(p->action==LS_THROAT){
            ls_gesture(t,0,78);ls_gesture(t,2,83);ls_gesture(t,3,0);
        }
    }
}
static int ls_lerp(int from,int to,int age,int span){
    return from+(to-from)*age/span;
}
static int ls_gain_curve(const LS_PlayerStyle *p,int u){
    return u<p->peak?ls_lerp(p->attack,p->body,u,p->peak):
        ls_lerp(p->body,p->tail,u-p->peak,128-p->peak);
}
static void ls_perform(int t,int fraction){
    const LS_Take *c=&ls.v.now;
    const LS_PlayerStyle *p=&ls_player_styles[c->patch[t]];
    int ticks=ls.duration[t],depth=c->knob[3];
    int u=((ticks-ls.off[t])*128+fraction)/ticks;
    int gain=ls_gain_curve(p,u);
    // Taper short notes. Never lift a zero fader or write into the take.
    int level=c->level[t];
    ls_volume(t,level?ls_bound(level+gain*ls_bound(ticks,1,3)/3,1,127):0);
    int a=ls.feature[t],value=0;
    if(p->action==LS_STRIKE){
        // Impact location is fixed at contact. Successive drum strokes
        // share the rhythm, but the three membranes have different ranges.
        value=p->amount*a/75;
    }else if(a&&u>=p->delay){
        int x=(u-p->delay)*128/(128-p->delay);
        // A roll reaches its speed early. Bow and air vibrato bloom late.
        int peak=p->action==LS_ROLL?36:76;
        int rise=x<peak?x*128/peak:(128-x)*128/(128-peak);
        value=p->amount*rise*a/(128*100);
    }
    value=ls_neutral(p)+value*depth/75;
    ls_gesture(t,ls_player_control(p),ls_bound(value,0,127));
}
static void ls_begin_note(int t,int ticks,int art){
    const LS_PlayerStyle *p=&ls_player_styles[ls.v.now.patch[t]];
    ls.duration[t]=ls.off[t]=ticks;
    if(ls_persistent(t))return; // ls_pedal owns the unbroken breath
    int a=art?100:0;
    if(p->action==LS_STRIKE)a=ls.v.now.patch[t]==12?55:art;
    else if(p->action==LS_MOUTH||p->action==LS_THROAT)a=65;
    else if(t!=ls.v.lead){
        // Keep the answers quieter. A roll is reserved for a single
        // long final reply when the leading player has no ornament.
        if(p->action==LS_ROLL){
            int busy=ls_roll(1,4)<ls.v.now.knob[3]+15+ls_reading.ornament;
            a=!busy&&ticks>=5&&ls.v.step+ticks==ls.v.length?69:0;
        }else a=ticks>=4?42:0;
    }
    ls.feature[t]=a;
    ls_perform(t,0);
}
static void ls_perform_block(void){
    if(!ls.interval)return;
    int fraction=ls_bound((int)(ls.clock*128u/ls.interval),0,127);
    for(int t=0;t<4;t++)if(ls.sounding[t]&&!ls_persistent(t))
        ls_perform(t,fraction);
}
