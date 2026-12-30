// SPDX-License-Identifier: AGPL-3.0-only
// Audio-thread state machine. No allocation, IO, display work or wall clock.
// Inputs are detents, button edges and chromatic key indices from the FM-1.
#include <stdint.h>
typedef struct { uint8_t bpm, parts, space, density, variation, ornament, patch[4], level[4]; } LS_Preset;
typedef struct { uint8_t a,b,key,velocity; } LS_Note;
typedef struct { uint16_t index; uint8_t length,count,lead; } LS_Line;
#include "score.h"
#include "startup.h"

enum { L_FX, L_SCL, L_ENV, L_LFO, L_EDIT, L_GLO, L_HOME, L_SAVE, L_ARP,
       L_SEQ, L_PLAY, L_REC, L_DOWN, L_UP };
enum { L_NORMAL, L_MIX, L_BOOK };
enum { L_GLO_UP,L_GLO_TAP,L_GLO_SELECT };
enum { L_NONE,L_AMB,L_RESPONSE,L_SIZE,L_LAST,L_SAVED,L_PHRASE,L_FLOW,L_MUTED,
       L_END,L_OCT,L_CANCEL,L_CASCADE,L_TEMPO,L_NEW,L_RECALL,L_KNOB };
typedef struct {
    uint32_t seed;
    uint8_t id,palette,bpm,parts,knob[4],level[4],muted,patch[4];
} LS_Take;
typedef struct {
    LS_Take now;
    uint32_t whites;
    uint8_t page,play,loop,flow,thin,answer,ambient,bar,step,length,chapter,lead;
    uint8_t note[4],flash[4],msg,msgValue,selected,slots,pick,done;
    int8_t oct,queuedId,queuedBar;
    uint8_t listening,reply,glo;
    uint32_t toast,opening;
} LS_View;
typedef struct {
    LS_View v;
    LS_Take previous,book[8];
    uint32_t random,grid,clock,interval,blink;
    uint32_t gloTime,audition;
    uint8_t auditionPart;
    uint8_t hasPrev,loaded,off[4],sounding[4],idx,last,turn;
    uint8_t input[8],n,delay,echo,cascade,heldKey[16],lastWhite,live;
    LS_Line line;
} LS_Player;
static LS_Player ls;
static const uint8_t ls_white[16]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static const uint8_t ls_black[11]={1,3,5,8,10,13,15,17,20,22,25};
static const uint8_t ls_ambience[]={0,2,6,1};
#define LS_UNIT (44100u*15u)
#define LS_MS(ms) ((ms)*441u/10u)
static int ls_bound(int x,int a,int b){return x<a?a:x>b?b:x;}
static int ls_wrap(int x,int n){return (x%n+n)%n;}
static uint32_t ls_hash(uint32_t x){
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);
}
static uint32_t ls_next(void){ls.random=ls.random*1664525u+1013904223u;return ls.random;}
static int ls_roll(int step,int salt){
    return (int)(ls_hash(ls.v.now.seed+ls.v.bar*307u+step*17u+salt*829u)%100u);
}
static const LS_Preset *ls_preset(void){return &ls_sets[ls.v.now.id*3+ls.v.now.palette];}
// Choices follow the part's musical role. Only use the 22 instruments already
// in the arrangements. The first chair must support the full keyboard sweep.
typedef struct {uint8_t count,patch[7];} LS_Options;
static const LS_Options *ls_options(const LS_Take *c,int part){
    static const LS_Options pluck={5,{0,4,5,6,11}},answer={4,{1,15,18,2}},
        wind={3,{2,18,20}},colour={5,{22,10,6,11,12}},
        drone={7,{53,20,35,22,41,39,33}},low={6,{53,20,35,22,41,39}},
        offbeat={4,{52,6,10,33}},drum={3,{27,42,29}};
    static const LS_Options *const bank[3][4]={
        {&pluck,&answer,&wind,&colour},
        {&pluck,&drone,&wind,&colour},
        {&pluck,&offbeat,&low,&drum}
    };
    return bank[c->palette][part];
}
static int ls_option_index(const LS_Take *c,int part){
    const LS_Options *list=ls_options(c,part);
    for(int i=0;i<list->count;i++)if(list->patch[i]==c->patch[part])return i;
    return 0;
}
static int ls_fit(int k,int patch){
    const uint8_t *r=ls_range[patch];
    while(k<r[0]) k+=12;
    while(k>r[1]) k-=12;
    return k;
}
static int ls_scale(int degree){
    static const uint8_t scale[5]={0,2,4,7,9};
    degree+=25;
    return (ls.v.now.id?53:48)-60+(degree/5)*12+scale[degree%5];
}
static int ls_move(int k,int steps){
    int d=0;
    while(ls_scale(d)<k)d++;
    while(ls_scale(d)>k)d--;
    return ls_scale(d+steps);
}
static void ls_tip(int msg,int value){
    ls.v.msg=msg; ls.v.msgValue=value; ls.v.toast=44100u*3u/2u;
}
static void ls_quiet(int t){
    if(ls.sounding[t]) ls_key(t,ls.sounding[t],0);
    ls.sounding[t]=ls.off[t]=0;
}
static void ls_clear(void){
    for(int t=0;t<4;t++){
        ls_stop(t); ls.sounding[t]=ls.off[t]=ls.v.flash[t]=0;
    }
    ls.cascade=ls.n=ls.delay=ls.echo=ls.live=0;
    ls.v.opening=ls.audition=0;
    ls.v.listening=ls.v.reply=0; ls.v.whites=0;
}
static void ls_flash(int t,int k){ls.v.note[t]=k; ls.v.flash[t]=12;}
static void ls_sound(int t,int k,int vel,int ticks,int art){
    LS_Take *c=&ls.v.now;
    if(t>=c->parts || (c->muted>>t&1) || (ls.v.thin&&t!=ls.v.lead))return;
    if(!t&&(ls.v.whites||ls.cascade||ls.v.reply))return;
    int z=c->patch[t];
    ls_quiet(t);
    if(z!=52&&z!=53&&z!=27&&z!=29&&z!=42){
        // A single, restrained feature on one long note per phrase.
        ls_gesture(t,0,art&&z==5?61:0);
        ls_gesture(t,1,art&&z!=5?34:0);
    }
    ls_key(t,k,ls_bound(vel,1,124));
    ls.sounding[t]=k; ls.off[t]=ticks; ls_flash(t,k);
}
static void ls_arrange(void){
    LS_Take *c=&ls.v.now;
    const LS_Preset *p=ls_preset();
    c->parts=p->parts;c->muted=0;
    for(int i=0;i<4;i++){
        c->level[i]=p->level[i];c->patch[i]=p->patch[i];
    }
}
static void ls_defaults(int id,int pal){
    LS_Take *c=&ls.v.now;
    c->id=id; c->palette=pal<0?ls_default[id]:pal;
    const LS_Preset *p=ls_preset();
    c->bpm=p->bpm;ls_arrange();
    c->knob[0]=id?70:25; c->knob[1]=p->density; c->knob[2]=p->variation; c->knob[3]=p->ornament;
}
static void ls_apply_part(int t){
    static const int pans[]={60,79,43,66};
    ls_patch(t,ls.v.now.patch[t],pans[t]);
    ls_volume(t,ls.v.now.level[t]);
}
static void ls_patch_all(void){
    for(int t=0;t<4;t++)ls_apply_part(t);
    ls_space(ls_preset()->space,ls_ambience[ls.v.ambient],2);
}
static int ls_section(int bar){
    int i=0;
    while(i<4 && bar>=ls_cut[i+1]) i++;
    return i;
}
static void ls_locate(int bar){
    ls.v.bar=bar; ls.v.chapter=ls_section(bar);
    ls.loaded=0; ls.v.step=ls.v.done=0; ls.v.length=1;
    ls.clock=0; ls.interval=0;
    ls.v.queuedBar=-1; ls.v.queuedId=-1;
}
static void ls_change(LS_Take next){
    ls.previous=ls.v.now; ls.hasPrev=1;
    ls_clear(); ls.v.now=next; ls_patch_all();
    ls.grid=0; ls.v.loop=0; ls_locate(0);
}
static void ls_title(int id){
    LS_Take old=ls.v.now;
    ls_defaults(id,-1);
    ls.v.now.seed=ls_next();
    LS_Take next=ls.v.now;
    ls.v.now=old; ls_change(next);
}
static void ls_regen(void){
    LS_Take next=ls.v.now; next.seed=ls_next();
    ls_change(next); ls_tip(L_NEW,0);
}
static void ls_start_line(void){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    int f=c->knob[0],id=c->id;
    // Anchor the recap to the exact same subject used for the exposition.
    int quote=v->bar==24 || (id==1&&v->bar==13);
    int ticket=(int)(ls_hash(c->seed+(quote?3:v->bar))%100);
    int bank=f>=75?(ticket<(f-75)*4?0:1):(ticket<f*4-200?1:2);
    if(!id){
        // In Drifting Cups, fidelity is the tendency to keep returning to one flute cell.
        bank=ticket<f?(int)(c->seed%3):ticket%3;
    }else if(!f){id=0;bank=ticket%3;}
    else if(f<50 && ticket>2*f)id=0;
    ls.line=ls_lines[(id*3+bank)*30+v->bar];
    int lead=ls.line.lead;
    if(lead>=c->parts || c->palette==2 || (c->palette==1&&lead==1))lead=0;
    v->lead=lead; v->step=0; v->length=ls.line.length;
    ls.idx=0; ls.last=ls_head[ls.line.index].key; ls.loaded=1;
    ls.turn=ls_roll(0,3)%ls.line.count;
    if(!c->knob[3] || ls_roll(1,4)>=c->knob[3]+15)ls.turn=255;
}
static void ls_phrase_step(void){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    int i=v->step,b=v->bar,lead=v->lead;
    int energy=b<3?24+12*b:b<9?58:b<18?65+(b-9)*2:b<23?105:ls_bound(82-(b-23)*13,0,82);
    int density=(c->knob[1]*energy)/68;
    int isQuote=(b==3||b==24||(c->id==1&&b==13));
    if(ls.idx<ls.line.count){
        const LS_Note *e=&ls_head[ls.line.index+ls.idx];
        if(e->a==i){
            int k=e->key,len=e->b-i;
            int role=ls_roll(i,7);
            if(!isQuote && b<29 && ls.idx && ls.idx+1<ls.line.count &&
               role<c->knob[2]*(120-c->knob[0])/100)
                k=ls_move(k,(ls_roll(i,8)>49?1:-1)*(b==21?2:1));
            if(!isQuote && b>8 && b<23 && ls_roll(0,59)<c->knob[2]/2)
                k=ls_move(k,(ls_roll(0,35)%3)-1);
            ls.last=k=ls_fit(k,c->patch[lead]);
            int accent=ls.idx==ls.turn&&len>=2;
            ls_sound(lead,k,e->velocity+ls_roll(i,9)%9-4,len,accent);
            ls.idx++;
        }
    }
    if(!density||b==29)return;
    if(c->palette==2){
        int blade=c->id==10&&c->knob[0],wine=c->id==8&&c->knob[0];
        int tick=(int)(ls.grid%(blade?14u:8u));
        int strike=blade?(tick==0||tick==4||tick==8):wine?(tick==0||tick==3||tick==6):!(tick%4);
        if((blade&&(!b||b==17||b==23||b>=28))||(wine&&(b==13||b==21)))return;
        if(strike&&(!wine||(b>=2&&b!=22&&b<26)) &&
           (!tick||ls_roll(i,14)<density+20))
            ls_sound(3,tick?43:40,tick?87:110,2,0);
        if((!tick||tick==(blade?8:6))&&b<28)
            ls_sound(2,ls_scale(tick?-2:-5),56,!tick?(blade?7:5):2,0);
        if(!strike && (tick%2) && ls_roll(i,16)<density+6)
            ls_sound(1,ls_fit(ls_move(ls.last,-2),c->patch[1]),blade?74:58,1+(tick%3==0),0);
        return;
    }
    if(c->palette==1 && i==0 && b<28){
        int k=ls_scale((b%5==2||b==17)?-2:-5);
        ls_sound(1,ls_fit(k,c->patch[1]),55,ls_bound(v->length-2,2,16),0);
    }
    // Leave the first attack exposed. Let the second player catch the
    // previous tone in the gaps, then add a short reply and low punctuation.
    for(int t=0;t<c->parts;t++){
        if(t==lead || (c->palette==1&&t==1))continue;
        int lag=(t+4-lead)%4;
        int gap=lag==1?4:lag==2?6:8;
        if(c->id==9)gap=8;
        if(i%gap!=lag || ls_roll(i,20+t)>=density+12-lag*5)continue;
        int k=ls_move(ls.last,lag==1?-2:lag==2?2:-5);
        int dur=ls_bound(v->length-i,1,lag==1?4:2);
        ls_sound(t,ls_fit(k,c->patch[t]),44+energy/5,dur,0);
    }
}
// White keys take the first chair. Releasing the last key leaves one beat
// of space. The echo inverts its last interval and returns to the ensemble.
static void ls_live_velocity(int k,int velocity){
    if(ls.live)ls_key(0,ls.live,0);
    ls_quiet(0);
    ls.live=k;
    if(k){ls_gesture(0,0,0);ls_gesture(0,1,0);ls_key(0,k,velocity);ls_flash(0,k);}
}
static void ls_live(int k){ls_live_velocity(k,97);}
// Audition one settled choice only. Pressing a pad or starting playback
// cancels both the pending attack and any note currently being previewed.
static void ls_audition_stop(void){
    if(!ls.audition)return;
    ls_quiet(ls.auditionPart);
    ls.v.flash[ls.auditionPart]=0;
    ls.audition=0;
}
static void ls_audition_tick(uint32_t frames){
    if(!ls.audition)return;
    if(frames>=ls.audition){ls_audition_stop();return;}
    if(ls.audition>LS_MS(300)&&ls.audition-frames<=LS_MS(300)){
        int t=ls.auditionPart;
        LS_Take *c=&ls.v.now;
        int k=c->palette==2&&t==3?40:ls_fit(ls_scale(4),c->patch[t]);
        ls_sound(t,k,65,1,0);
    }
    ls.audition-=frames;
}
static void ls_choose_part(int t,int delta){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    const LS_Options *list=ls_options(c,t);
    int z=list->patch[ls_wrap(ls_option_index(c,t)+delta,list->count)];
    if(z==c->patch[t])return;
    ls_quiet(t);v->flash[t]=0;
    if(!t&&ls.live)ls_live(0);
    c->patch[t]=z;
    ls_apply_part(t);
    ls_space(ls_preset()->space,ls_ambience[v->ambient],2);
    if(!t&&v->whites){
        // A held key follows the new instrument, including stacked-key releases.
        for(int j=0;j<16;j++)if(v->whites>>j&1)
            ls.heldKey[j]=ls_fit(ls_scale(j-4+v->oct*5),z);
        ls_live(ls.heldKey[ls.lastWhite]);
    }else if(!v->play&&!v->whites&&!ls.cascade&&t<c->parts&&!(c->muted>>t&1)&&c->level[t]){
        ls.auditionPart=t;ls.audition=LS_MS(380);
    }
}
static void ls_brush(int velocity){
    // Fit the whole sweep. Wrapping a single high note would reverse its direction.
    const uint8_t *r=ls_range[ls.v.now.patch[0]];
    int d=3+5*ls.v.oct;
    while(ls_scale(d+7)>r[1])d--;
    while(ls_scale(d)<r[0])d++;
    ls_live_velocity(ls.cascade==1?0:ls_scale(d+9-ls.cascade),velocity);
    ls.cascade--;
}
// Sample time + 1 while opening. The transport, seed and phrase stay untouched.
enum { LS_SEAL_MS=280, LS_ART_MS=1480, LS_OPEN_MS=2080 };
static void ls_opening_start(void){
    LS_View *v=&ls.v;
    if(v->opening||v->play||v->page||v->whites||v->reply||v->listening||ls.live||ls.cascade)return;
    if(v->glo)return;
    ls_audition_stop();
    ls.cascade=9;v->opening=1;
}
static void ls_opening_skip(void){
    if(!ls.v.opening)return;
    ls.v.opening=ls.cascade=0;
    if(ls.live)ls_live(0);
    ls.v.flash[0]=0;
}
static void ls_opening_tick(uint32_t frames){
    // A light pickup, a quicker pass through the middle, then let the top string ring.
    static const struct {uint16_t ms;uint8_t velocity;} notes[]={
        {140,48},{236,54},{314,61},{380,66},{436,68},{487,60},{542,53},{618,66},{953,0}
    };
    ls.v.opening+=frames;
    unsigned i=9-ls.cascade;
    if(ls.cascade&&ls.v.opening>LS_MS(notes[i].ms))ls_brush(notes[i].velocity);
    if(ls.v.opening>LS_MS(LS_OPEN_MS))ls.v.opening=0;
}
static void ls_reply_step(void){
    LS_View *v=&ls.v;
    if(ls.cascade){ls_brush(97);return;}
    if(!v->play||!v->answer||v->whites||!ls.n)return;
    if(ls.delay&&--ls.delay)return;
    if(ls.n<2||ls.echo>=ls.n){
        if(v->reply)ls_live(0);
        ls.n=v->listening=v->reply=0;
    }else{
        v->reply=1; v->listening=0;
        int k=ls.input[ls.n-1-ls.echo];
        if(ls.echo+1==ls.n)k=ls_move(k,-1);
        ls_live(ls_fit(k,v->now.patch[0]));
        ls.echo++;ls.delay=2;
    }
}
static void ls_grid(void){
    LS_View *v=&ls.v;
    for(int t=0;t<4;t++)if(ls.off[t]&&!--ls.off[t])ls_quiet(t);
    ls_reply_step();
    if(!v->play)return;
    if(ls.loaded && ++v->step>=v->length){
        ls.loaded=0;
        if(v->queuedId>=0)ls_title(v->queuedId);
        else if(v->queuedBar>=0){ls.grid=0;ls_locate(v->queuedBar);}
        else if(!v->loop){
            if(v->bar==29){
                if(v->flow)ls_regen();
                else {ls_clear();v->play=0;v->step=v->length-1;v->done=1;ls_tip(L_END,0);return;}
            }else{v->bar++;v->chapter=ls_section(v->bar);}
        }else ls.grid-=v->length;
    }
    if(!ls.loaded)ls_start_line();
    ls_phrase_step();
    ls.grid++;
}
static void ls_tick(uint32_t frames){
    LS_View *v=&ls.v;
    if(v->glo==L_GLO_TAP&&(ls.gloTime+=frames)>=LS_MS(350))v->glo=L_GLO_SELECT;
    ls_audition_tick(frames);
    if(v->toast){if(v->toast<=frames)v->toast=v->msg=0;else v->toast-=frames;}
    ls.blink+=frames;
    if(ls.blink>=1536){
        ls.blink-=1536;
        for(int t=0;t<4;t++)if(v->flash[t])v->flash[t]--;
    }
    if(v->opening){ls_opening_tick(frames);return;}
    if(!v->play&&!ls.cascade)return;
    ls.clock+=frames*v->now.bpm;
    if(ls.clock>=ls.interval){
        ls.clock-=ls.interval;
        ls_grid();
        // A tiny breath at either end, with a straight grid in Pulse.
        int breathe=v->now.palette!=2;
        ls.interval=LS_UNIT+((breathe&&v->play)?
            (v->step==0||v->step+2>=v->length?30000:-4400):0);
    }
}
static void ls_seek(int bar){
    if(ls.v.play){ls.v.queuedBar=ls.v.queuedBar==bar?-1:bar;ls.v.queuedId=-1;}
    else {ls_locate(bar);ls.grid=0;}
}
static void ls_mute(int t){
    LS_View *v=&ls.v;
    if(t==4)v->now.muted=0;
    else if(t<v->now.parts){
        v->now.muted^=1<<t;
        if(v->now.muted>>t&1)ls_quiet(t);
    }else return;
    ls_tip(L_MUTED,t);
}
static void ls_pad(int k,int down){
    LS_View *v=&ls.v;
    if(k<0||k>=27)return;
    if(down){ls_opening_skip();ls_audition_stop();}
    for(int j=0;j<11;j++)if(k==ls_black[j]){
        if(!down)return;
        if(j<5)ls_seek(ls_cut[j]);
        else if(j<10)ls_mute(j-5);
        else if(!v->whites){
            ls.n=v->reply=v->listening=0;ls.cascade=9;
            if(!v->play)ls.interval=ls.clock=0;
            ls_tip(L_CASCADE,0);
        }
        return;
    }
    int j=0;
    while(j<16&&ls_white[j]!=k)j++;
    if(j==16)return;
    if(down){
        if(v->reply||ls.cascade)ls.n=v->reply=ls.cascade=0;
        int pitch=ls_fit(ls_scale(j-4+v->oct*5),v->now.patch[0]);
        ls.heldKey[j]=pitch; ls.lastWhite=j;v->whites|=1u<<j;
        ls_live(pitch);
        if(v->answer&&v->play){
            if(ls.n==8){for(int n=1;n<8;n++)ls.input[n-1]=ls.input[n];ls.n--;}
            ls.input[ls.n++]=pitch;ls.echo=0;v->listening=1;
        }
    }else if(v->whites>>j&1){
        v->whites&=~(1u<<j);
        if(v->whites&&j==ls.lastWhite){
            for(int n=15;n>=0;n--)if(v->whites>>n&1){ls.lastWhite=n;ls_live(ls.heldKey[n]);break;}
        }else if(!v->whites){ls_live(0);ls.delay=4;}
    }
}
static void ls_turn(int encoder,int delta){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    if(!delta||encoder<0||encoder>6)return;
    ls_opening_skip();ls_audition_stop();
    delta=ls_bound(delta,-64,64);
    if(v->page==L_BOOK){
        v->pick=ls_wrap(v->pick+delta,v->slots+1);return;
    }
    if(!encoder){
        c->bpm=ls_bound(c->bpm+delta,40,160);ls_tip(L_TEMPO,0);
    }else if(encoder==1){
        int newPal=ls_wrap(c->palette+delta,3);
        ls_clear();ls.grid=0;c->palette=newPal;
        ls_arrange();ls_patch_all();ls_locate(v->bar);
    }else if(encoder==2){
        int id=ls_wrap((v->queuedId<0?c->id:v->queuedId)+delta,11);
        if(!v->play)ls_title(id);
        else {v->queuedBar=-1;v->queuedId=id==c->id?-1:id;}
        v->toast=0;
    }else{
        int i=encoder-3;
        if(v->glo){
            v->glo=L_GLO_SELECT;
            ls_choose_part(i,delta);
        }else if(v->page==L_MIX){
            c->level[i]=ls_bound(c->level[i]+2*delta,0,127);
            ls_volume(i,c->level[i]);
        }else{
            c->knob[i]=ls_bound(c->knob[i]+delta*2,0,100);
        }
        v->selected=i;ls_tip(L_KNOB,0);
    }
}
static void ls_button(int b,int down){
    LS_View *v=&ls.v;
    if(down){ls_opening_skip();ls_audition_stop();}
    if(b==L_GLO){
        // Any K detent claims the hold immediately, even before the hint appears.
        if(down){
            if(v->page!=L_BOOK&&!v->glo){
                v->glo=L_GLO_TAP;ls.gloTime=0;v->toast=0;
            }
        }else if(v->glo){
            if(v->glo==L_GLO_TAP)v->page=v->page==L_MIX?L_NORMAL:L_MIX;
            v->glo=L_GLO_UP;
            if(v->msg==L_KNOB)v->toast=0;
        }
        return;
    }
    if(b==L_LFO){
        v->thin=down;
        if(down)for(int t=0;t<4;t++)if(t!=v->lead)ls_quiet(t);
    }
    if(!down)return;
    if(b==L_HOME||b==L_SAVE)v->glo=L_GLO_UP;
    if(b==L_HOME){
        if(v->queuedId>=0||v->queuedBar>=0)ls_tip(L_CANCEL,0);
        else v->toast=0;
        v->page=L_NORMAL;v->queuedId=v->queuedBar=-1;return;
    }
    if(b==L_SAVE){
        if(v->page!=L_BOOK){v->page=L_BOOK;v->pick=0;return;}
        if(!v->pick){
            if(v->slots<8)v->slots++;
            for(int i=v->slots-1;i>0;i--)ls.book[i]=ls.book[i-1];
            ls.book[0]=v->now;ls_tip(L_SAVED,v->slots);
        }else{ls_change(ls.book[v->pick-1]);ls_tip(L_RECALL,v->pick);}
        v->page=L_NORMAL;return;
    }
    if(v->page==L_BOOK&&b!=L_PLAY)return;
    switch(b){
    case L_FX:
        v->ambient=(v->ambient+1)%4;ls_space(ls_preset()->space,ls_ambience[v->ambient],2);
        ls_tip(L_AMB,v->ambient);break;
    case L_SCL:
        v->answer^=1;
        if(v->reply)ls_live(0);
        v->reply=v->listening=ls.n=0;
        ls_tip(L_RESPONSE,v->answer);break;
    case L_ENV:
        v->now.parts=v->now.parts%4+1;
        v->now.muted&=(1<<v->now.parts)-1;
        for(int i=v->now.parts;i<4;i++)ls_quiet(i);
        if(v->lead>=v->now.parts)v->lead=0;
        ls_tip(L_SIZE,v->now.parts);break;
    case L_EDIT:
        if(ls.hasPrev){ls_change(ls.previous);ls_tip(L_LAST,0);}
        else ls_tip(L_LAST,1);
        break;
    case L_ARP:v->loop^=1;ls_tip(L_PHRASE,v->loop);break;
    case L_SEQ:v->flow^=1;ls_tip(L_FLOW,v->flow);break;
    case L_PLAY:
        if(v->play){
            v->play=0;ls_clear();
            if(v->queuedId>=0)ls_title(v->queuedId);
            else if(v->queuedBar>=0){ls.grid=0;ls_locate(v->queuedBar);}
        }else{
            if(v->done){ls_locate(0);ls.grid=0;}
            v->play=1;v->toast=0;
        }
        break;
    case L_REC:ls_regen();break;
    case L_DOWN:case L_UP:
        v->oct=ls_bound(v->oct+(b==L_DOWN?-1:1),-1,1);ls_tip(L_OCT,v->oct+1);break;
    }
}
static void ls_init(uint32_t seed,uint32_t mode){
    static const LS_Player blank;ls=blank;
    ls.random=seed;ls.v.now.seed=seed;ls.v.answer=1;
    if(!ls_valid_mode(mode))mode=ls_mode(0,ls_default[0],1);
    ls.v.flow=(mode>>6)&1;
    ls_defaults(mode&15,(mode>>4)&3);
    ls_patch_all();ls_locate(0);
}
static uint32_t ls_lamps(const LS_View *v){
    uint32_t keys=1u<<ls_black[v->chapter];
    for(int i=0;i<4;i++)if(i<v->now.parts&&!(v->now.muted>>i&1))keys|=1u<<ls_black[i+5];
    for(int j=0;j<16;j++){
        int pitch=ls_fit(ls_scale(j-4+v->oct*5),v->now.patch[0]);
        if((v->whites>>j&1)||(v->flash[v->lead]>6&&pitch==v->note[v->lead]))
            keys|=1u<<ls_white[j];
    }
    return keys;
}
static uint32_t ls_buttons(const LS_View *v){
    return (!!v->ambient)|(v->answer<<1)|(v->thin<<3)|((v->page==L_MIX||v->glo)<<5)|
        ((v->page==L_BOOK)<<7)|(v->loop<<8)|(v->flow<<9)|(v->play<<10)|
        ((v->oct<0)<<12)|((v->oct>0)<<13);
}
