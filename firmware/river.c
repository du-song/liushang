// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Audio-thread state machine. No allocation, IO, display work or wall clock.
// Inputs are detents, button edges and chromatic key indices from the FM-1.
#include <stdint.h>
typedef struct { uint8_t bpm, parts, space, density, variation, ornament, patch[4], level[4]; } LS_Preset;
typedef struct { uint8_t a,b,key,velocity; } LS_Note;
typedef struct { uint16_t index; uint8_t length,count,lead; } LS_Line;
#include "score.h"
#include "slot.h"
#include "ls_voices.h"
_Static_assert(sizeof ls_default==LS_TITLES,"score titles out of sync");
_Static_assert(LS_VOICES==sizeof ls_range/sizeof *ls_range,"voice ranges out of sync");

enum { L_FX, L_SCL, L_ENV, L_LFO, L_EDIT, L_GLO, L_HOME, L_SAVE, L_ARP,
       L_SEQ, L_PLAY, L_REC, L_DOWN, L_UP };
enum { L_NORMAL, L_MIX, L_BOOK, L_PATCH, L_ART, L_HELP, L_SHARE, L_SPACE };
enum { L_NONE,L_AMB,L_RESPONSE,L_SIZE,L_LAST,L_SAVED,L_FLOW,L_MUTED,
       L_OCT,L_CASCADE,L_TEMPO,L_NEW,L_RECALL,L_KNOB,L_TEMP,L_CLEARED,L_RESET_ERR,L_FX_RESET,L_AMB_LEVEL };
enum { LS_IDLE, LS_TAP, LS_ASK, LS_HOLD, LS_ERASE };
#if BOARD_SMK37
typedef uint64_t LS_Keys;
enum { LS_KEY_COUNT=37, L_FADER=L_AMB_LEVEL+1, L_BANK, L_PADS };
#else
typedef uint32_t LS_Keys;
enum { LS_KEY_COUNT=16 };
#endif
typedef struct {
#if BOARD_SMK37
    uint8_t padGuide,drums,levels,faderTarget,faderPickup;
#endif
    LS_Take now;
    LS_Keys whites;
    LS_Slot shared;
    uint8_t page,play,playback,shareReturn,bar,step,length,chapter,lead;
    uint8_t note[4],flash[4],msg,msgValue,selected,slots,pick,done;
    int16_t queuedId; // -1 means no pending title, 0..255 are IDs
    int8_t queuedBar,oct;
    uint8_t listening,reply,confirm,savedSlot,brushKey,english,homeArt;
    uint32_t saveTime,revision,resetTime;
    uint8_t reset;
    uint32_t toast,opening,languageTime;
} LS_View;
typedef struct {
    int8_t rise,fall,swing,stress;
    uint8_t reply;
} LS_Memory;
typedef struct {
    int32_t wait;
    uint32_t shape;
    int8_t origin;
    uint8_t lo,hi,pos,start,goal,crossed,phase;
} LS_Stroke;
typedef struct {
    uint8_t rev[4],dly[4],size,shim,bpm,div,mix,feedback;
} LS_Bus;
typedef struct {
    LS_Bus bus;
    uint32_t fxTime,fxClock;
    uint8_t pressure;
    LS_View v;
    LS_Memory memory;
    LS_Take previous,book[LS_PLACES];
    uint8_t entering,brushForm,brushCount,brushHeld;
    LS_Stroke stroke;
    uint32_t random,grid,clock,interval,blink,passes;
    uint8_t renderOnce;
    uint32_t recTime,homeTime,ambTime;
    uint8_t hasPrev,loaded,off[4],sounding[4],idx,last,turn;
    uint8_t input[8],n,delay,echo,cascade,heldKey[LS_KEY_COUNT],lastWhite,live;
#if BOARD_SMK37
    uint8_t heldVelocity[LS_KEY_COUNT];
#endif
    uint8_t style,partner,extra,brush,pedalAge;
    uint8_t duration[4],feature[4];
    LS_Line line;
} LS_Player;
static LS_Player ls;
// Last automatic fade completed on the LCD. Checking only the idle timer
// here would fail because the scan that presses HOME also resets it.
static volatile uint8_t ls_art_visible;
static void ls_home_cancel(void){
    ls.homeTime=ls.v.homeArt=ls.v.languageTime=0;
}
static void ls_wake(void){
    ls.ambTime=ls.fxTime=0;
    ls_home_cancel();
    if(ls.v.page==L_ART||ls.v.page==L_HELP||ls.v.page==L_SHARE)ls.v.page=L_NORMAL;
    ls_art_visible=0;
}
static const uint8_t ls_white[16]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static const uint8_t ls_black[11]={1,3,5,8,10,13,15,17,20,22,25};
static const uint8_t ls_ambience[]={0,2,6,1};
_Static_assert(sizeof ls_ambience==LS_AMBIENCES,"ambience catalog");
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
typedef struct {uint16_t count;const uint8_t *patch;} LS_Options;
static const LS_Options *ls_options(const LS_Take *c,int part){
    // Menu position is never a stored ID. Size each list from its actual entries.
    #define LS_MENU(name,...) static const uint8_t name##_ids[]={__VA_ARGS__}; \
        static const LS_Options name={sizeof name##_ids,name##_ids}
    LS_MENU(pluck,0,4,5,6,11);
    LS_MENU(answer,1,15,18,2);
    LS_MENU(silk,2,18,20,0);
    LS_MENU(wind,2,18,20);
    LS_MENU(colour,22,10,6,11,12);
    LS_MENU(drone,53,20,35,22,41,39,33);
    LS_MENU(low,53,20,35,22,41,39);
    LS_MENU(offbeat,52,6,10,33);
    LS_MENU(drum,27,42,29);
    #undef LS_MENU
    static const LS_Options *const bank[3][4]={
        {&pluck,&answer,&silk,&colour},
        {&pluck,&drone,&wind,&colour},
        {&pluck,&offbeat,&low,&drum}
    };
    return bank[c->palette][part];
}
static int ls_option_index(const LS_Take *c,int part){
    const LS_Options *list=ls_options(c,part);
    for(int i=0;i<list->count;i++)if(list->patch[i]==c->patch[part])return i;
    return -1;
}
static int ls_fit(int k,int patch){
    const uint8_t *r=ls_range[patch];
    while(k<r[0]) k+=12;
    while(k>r[1]) k-=12;
    return k;
}
static int ls_degree(const LS_Take *take,int degree){
    static const uint8_t scale[5]={0,2,4,7,9};
    degree+=25;
    return (take->id?53:48)-60+(degree/5)*12+scale[degree%5];
}
static int ls_scale(int degree){return ls_degree(&ls.v.now,degree);}
// The generated parts fit the instrument's preferred register. The white
// keys span three continuous octaves, even outside that register. Folding
// each note independently would put two or three keys on the same pitch.
static int ls_white_pitch(const LS_View *v,int j){
    return ls_degree(&v->now,j-4+5*v->oct);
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
#include "space.h"
#include "form.h"
#include "performance.h"
static void ls_quiet(int t){
    if(ls.sounding[t]){ls_key(t,ls.sounding[t],0);ls_rest(t);}
    ls.sounding[t]=ls.off[t]=0;
}
static void ls_clear(void){
    for(int t=0;t<4;t++){
        if(ls.sounding[t])ls_rest(t);
        ls_stop(t); ls.sounding[t]=ls.off[t]=ls.v.flash[t]=0;
    }
    ls.cascade=ls.brushHeld=ls.n=ls.delay=ls.echo=ls.live=ls.v.brushKey=0;
    ls.pressure=0;
    ls.v.opening=0;
    ls.v.listening=ls.v.reply=0; ls.v.whites=0;
}
static void ls_flash(int t,int k){ls.v.note[t]=k; ls.v.flash[t]=12;}
static void ls_sound(int t,int k,int vel,int ticks,int art){
    LS_Take *c=&ls.v.now;
    if(t>=c->parts || (c->muted>>t&1))return;
    if(!t&&(ls.v.whites||ls.cascade||ls.v.reply))return;
    ls_quiet(t);
    ls_begin_note(t,ticks,art);
    ls_key(t,k,ls_bound(vel,1,124));
    ls.sounding[t]=k; ls_flash(t,k);
}
static void ls_arrange(void){
    LS_Take *c=&ls.v.now;
    const LS_Preset *p=ls_preset();
    c->parts=p->parts;c->muted=0;ls_fx_reset(c);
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
static void ls_apply_ambience(void){
    const LS_Take *c=&ls.v.now;
    ls_space(ls_preset()->space,ls_ambience[c->ambient],c->ambLevel);
    if(ls.bus.bpm)ls_fx_apply(&ls.bus);
}
static void ls_patch_all(void){
    for(int t=0;t<4;t++)ls_apply_part(t);
    // Preserve the original sends for the opening strum.
    ls.bus.bpm=0;ls.fxClock=0;
    ls_apply_ambience();
}
static int ls_section(int bar){
    int i=0;
    while(i<4 && bar>=ls_cut[i+1]) i++;
    return i;
}
static void ls_locate(int bar){
    ls.memory.reply=0;
    ls.v.bar=bar; ls.v.chapter=ls_section(bar);
    ls.loaded=0; ls.v.step=ls.v.done=0; ls.v.length=1;
    ls.clock=0; ls.interval=0;
    ls.v.queuedBar=-1; ls.v.queuedId=-1;
}
static void ls_change(LS_Take next){
    ls.previous=ls.v.now; ls.hasPrev=1;
    ls_clear(); ls.v.now=next; ls_patch_all();
    ls.grid=0; ls.brushCount=0; ls_locate(0);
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
#include "arrangement.h"
// Evaluate a lead attack without side effects, also used on direct seeks.
static int ls_written_pitch(int j){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    const LS_Reading *d=&ls_reading;
    if(d->pivot){
        if(j==d->pivot)return ls_fit(d->pitch,c->patch[v->lead]);
        if(j==d->pivot+1&&d->tail)return ls_fit(d->tail,c->patch[v->lead]);
    }
    const LS_Note *e=ls_phrase_notes()+j;
    int k=e->key,i=e->a,b=v->bar,role=ls_roll(i,7);
    // Vary the approach and timing, but preserve each shared cadence.
    if(c->id==14&&c->knob[0]&&ls_sunset_landing(b)&&j+3>=ls.line.count)
        return ls_fit(k,c->patch[v->lead]);
    int strike=c->knob[0]&&c->id==10&&ls_double_strike(b)&&j<2;
    int inner=!ls_subject(c->id,b)&&!strike&&j&&j+1<ls.line.count;
    if(inner&&b<29&&role<c->knob[2]*(120-c->knob[0])/100)
        k=ls_move(k,(ls_roll(i,8)>49?1:-1)*(b==21?2:1));
    int delta=ls_line_transpose(b);
    if(delta)k=ls_move(k,delta);
    if(!j&&d->linked)k=d->previous;
    if(inner&&d->lift&&b>=18&&b<23&&role>=65)k=ls_move(k,d->lift);
    return ls_fit(k,c->patch[v->lead]);
}
// A turn inside a run of repeated notes, and a gentler register for
// isolated octave breaks. Use the unmodified neighbours so a direct
// seek, a remembered call and the sounding line make the same choice.
static int ls_pitch(int j){
    const LS_Take *c=&ls.v.now;
    int k=ls_written_pitch(j),n=ls.line.count;
    if(c->id<14||!c->knob[0]||!j||j+1>=n)return k;
    if(c->id==14&&ls_sunset_landing(ls.v.bar)&&j+3>=n)return k;
    int before=ls_written_pitch(j-1),after=ls_written_pitch(j+1);
    if(k==before&&k==after){
        int dir=((ls.v.bar+j)&1)?1:-1;
        int z=c->patch[ls.v.lead],turn=ls_move(k,dir);
        return turn==ls_fit(turn,z)?turn:ls_move(k,-dir);
    }
    int lo=before<after?before:after,hi=before>after?before:after;
    if(k>lo+12&&k>hi+6)k-=12;
    if(k<hi-12&&k<lo-6)k+=12;
    return ls_fit(k,c->patch[ls.v.lead]);
}
#include "phrase_memory.h"
#include "direction.h"
static void ls_start_line(void){
    LS_View *v=&ls.v;
    ls_develop();
    v->step=0; v->length=ls.line.length;
    ls.idx=0; ls.last=ls_phrase_notes()[0].key; ls.loaded=1;
    ls_anticipate();
    ls_articulation();
    ls_plan();
    // Before a held entrance, let a moving accompaniment answer late.
    // Keep the named exchanges, unisons and drum cycles intact.
    if(ls_direction.support<=-15&&ls.style==LS_BOW){
        ls.style=LS_ENDING;
        ls.extra=255;
    }
}
static void ls_phrase_step(void){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    int i=v->step,b=v->bar,lead=v->lead;
    int energy=b<3?24+12*b:b<9?58:b<18?65+(b-9)*2:b<23?105:ls_bound(82-(b-23)*13,0,82);
    LS_Reading *d=&ls_reading;
    energy=ls_bound(energy+d->shade*2/3+ls_direction.support,4,115);
    int density=(c->knob[1]*energy)/68;
    if(ls.idx<ls.line.count){
        const LS_Note *e=ls_phrase_notes()+ls.idx;
        if(e->a==i){
            int len=e->b-i,k=ls_pitch(ls.idx);
            ls.last=k;
            int velocity=e->velocity+ls_roll(i,9)%9-4;
            int gesture=c->knob[3]&&ls_roll(1,4)<c->knob[3]+15+d->ornament;
            int lean=ls.idx+1==ls.line.count?-5:ls.idx==0?4:0;
            velocity=velocity*(100+d->shade+lean+ls_inflection(ls.idx,ls.line.count))/100;
            int offset=(int)ls.idx-ls.turn;
            if(gesture&&ls.brush&&offset>=0&&offset<3)
                velocity+=(offset==0?9:offset==1?-6:-3);
            ls_sound(lead,k,velocity,len,gesture&&!ls.brush&&!offset);
            ls.idx++;
        }
    }
    if(c->palette==1)ls_pedal(energy);
    if(!density||b==29)return;
    if(c->palette==2)ls_pulse(energy,density);
    else ls_partners(energy,density);
}
// White keys take the first chair. Releasing the last key leaves one beat
// of space. The echo inverts its last interval and returns to the ensemble.
static void ls_live_velocity(int k,int velocity){
    if(ls.live)ls_key(0,ls.live,0);
    ls_quiet(0);
    ls.live=k;ls.v.brushKey=0;
    if(k){ls_gesture(0,0,0);ls_gesture(0,1,0);ls_key(0,k,velocity);ls_flash(0,k);}
}
static void ls_live(int k){ls_live_velocity(k,97);}
// A detent never strikes a note, even if the old patch has a held key.
static void ls_choose_part(int t,int delta){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    const LS_Options *list=ls_options(c,t);
    int at=ls_option_index(c,t);
    if(at<0)return;
    int z=list->patch[ls_wrap(at+delta,list->count)];
    if(z==c->patch[t])return;
    ls_quiet(t);v->flash[t]=0;
    if(!t){
        if(ls.live)ls_live(0);
        ls.cascade=ls.brushHeld=ls.n=v->listening=v->reply=0;
        v->whites=0;
    }
    c->patch[t]=z;
    ls_apply_part(t);
    if(ls.bus.bpm)ls_fx_apply(&ls.bus);
}
// Gesture choice has its own clock and counter. It cannot draw a new take.
static void ls_brush_begin(int greeting){
    const LS_View *v=&ls.v;
    unsigned shape=ls_hash(v->now.seed+v->now.id*47u+v->now.palette*67u);
    ls.brushForm=(shape+v->chapter+(greeting?0:ls.brushCount++))%4;
    ls.brushHeld=!greeting;
    if(greeting){ls.cascade=9;return;}
    // Use white keys 2..15. Allow one extra scale step around the instrument's
    // usual register. Freeze the range on key-down, just like a held white key.
    const uint8_t *r=ls_range[v->now.patch[0]];
    int lo=1,hi=14;
    while(lo<hi-4&&ls_white_pitch(v,lo+1)<r[0])lo++;
    while(hi>lo+4&&ls_white_pitch(v,hi-1)>r[1])hi--;
    LS_Stroke *s=&ls.stroke;
    s->origin=-4+5*v->oct;
    s->lo=lo;s->hi=hi;
    s->shape=ls_hash(shape+ls.brushCount*157u+v->bar*37u);
    int reverse=ls.brushForm&1,inside=ls.brushForm>=2;
    s->pos=s->start=reverse?hi-2*inside:lo+2*inside;
    s->goal=reverse==inside?hi:lo;
    s->crossed=!inside;
    s->phase=s->wait=0;
    ls.cascade=5;
}
// The opening stays an eight-note gesture in the instrument's usual register.
static void ls_opening_note(int index,int velocity){
    static const uint8_t paths[][8]={
        {0,1,2,3,4,5,6,7}, {7,6,5,4,3,2,1,0},
        {1,3,4,5,7,6,5,3}, {5,4,2,0,1,2,4,5}
    };
    const uint8_t *r=ls_range[ls.v.now.patch[0]];
    int d=3+5*ls.v.oct;
    while(ls_scale(d+7)>r[1])d--;
    while(ls_scale(d)<r[0])d++;
    ls_live_velocity(velocity?ls_scale(d+paths[ls.brushForm][index]):0,velocity);
    ls.cascade--;
}
// One continuous touch. Each sweep gets one draw, never a random pitch
// per note. The first crossing reaches the far side, then some turns come
// a few keys early. Always move at least three steps between later turns.
static void ls_brush_turn(LS_Stroke *s){
    s->shape=ls_hash(s->shape+0x9e3779b9u);
    int span=s->hi-s->lo;
    int back=s->goal>s->start;
    int room=(back?s->goal-s->lo:s->hi-s->goal)-3;
    int kind=(s->shape>>4)&7,inset=0;
    int drone=ls.v.now.palette==1;
    if(s->crossed&&room>0){
        // A short answering sweep returns to the same register. Drone
        // favours the lower strings, but still occasionally opens out.
        int trim=drone?(back?3:7):6;
        int limit=ls_bound(room,1,span*2/3);
        if(kind<trim)inset=1+(int)((s->shape>>22)%limit);
        if(drone&&!back&&kind<5&&inset<limit/2)inset=limit/2;
    }
    s->start=s->goal;
    s->goal=back?s->lo+inset:s->hi-inset;
    s->crossed=1;
}
// Return a delay in audio frames for the free textures. In Pulse it is
// measured in frames times BPM, the same units as the transport clock.
static int ls_brush_interval(LS_Stroke *s,int *velocity){
    const LS_Take *c=&ls.v.now;
    int length=s->goal-s->start,at=s->pos-s->start;
    if(length<0){length=-length;at=-at;}
    int turn=at==length;
    unsigned draw=s->shape;
    int weight=(int)((draw>>9)%11)-5;
    if(c->palette==2){
        // Attack immediately even between beats. Join the next playable
        // subdivision once, then carry fractional time across every turn.
        int unit=LS_UNIT/2,phase=s->phase;
        int accent=2+(int)((draw>>15)%5);
        // Let a syncopated accent ring over the next subdivision,
        // keeping the following downbeat available for the new attack.
        int stretch=(draw>>20)&3;
        int lean=phase==accent&&stretch&&at>1&&length-at>=2;
        int beats=phase!=7&&(lean||(turn&&stretch!=1))?2:1;
        int wait=unit*beats;
        if(ls.cascade==5&&ls.v.play){
            int skew=ls.clock%unit;
            phase=((ls.grid?(ls.grid-1)*2:0)+ls.clock/unit)&7;
            beats=skew>unit/3?2:1;
            wait=unit*beats-skew;
        }
        *velocity=66+weight+(phase==0?23:phase==accent?15:phase%2?0:6)+(turn?4:0);
        s->phase=(phase+beats)&7;
        return wait;
    }
    // Move the crest within the stroke, with no discontinuity in pitch.
    int crest=ls_bound(length*(3+(int)((draw>>16)%3))/8,1,length-1);
    int rise=at<crest?at*12/crest:(length-at)*12/(length-crest);
    int unit=ls_bound(LS_UNIT/(2*c->bpm),LS_MS(52),LS_MS(105));
    if(c->palette==1){
        // Long, softly connected swells with a little weight at the bottom.
        *velocity=51+weight+rise+(s->hi-s->pos)/2;
        int pace=33+(int)((draw>>20)%8)-rise;
        if(turn)pace+=s->pos<s->start?25:10;
        return unit*pace/16;
    }
    // Cantabile leans into a turn and breathes before the next pickup.
    *velocity=67+weight+rise+(at==crest?7:0)+(turn?5:0);
    int pace=19+(int)((draw>>20)%7)-rise*3/4;
    if(turn)pace+=8+(int)((draw>>23)%18);
    else if(at==crest&&((draw>>13)&3)==1)pace+=10;
    return unit*pace/16;
}
static void ls_brush_release(void){
    if(!ls.brushHeld)return;
    ls.brushHeld=0;
    if(ls.cascade==1)ls.stroke.wait=LS_MS(125);
}
static void ls_brush_tick(uint32_t frames){
    LS_Stroke *s=&ls.stroke;
    int tail=ls.cascade==1&&!ls.brushHeld;
    s->wait-=(int32_t)frames*(ls.v.now.palette==2&&!tail?ls.v.now.bpm:1);
    if(s->wait>0)return;
    if(tail){
        ls_live(0);ls.cascade=ls.v.flash[0]=0;
        return;
    }
    int velocity;
    s->wait+=ls_brush_interval(s,&velocity);
    ls.pressure=ls_bound(ls.pressure+24,0,76);
    ls_live_velocity(ls_scale(s->origin+s->pos),velocity);
    ls.v.brushKey=s->pos;
    if(s->pos==s->goal)ls_brush_turn(s);
    s->pos+=s->goal>s->pos?1:-1;
    // Four guaranteed attacks, then stay at one until release. No counter
    // or elapsed time grows with the duration of the held key.
    if(ls.cascade>1)ls.cascade--;
    if(ls.cascade==1&&!ls.brushHeld)s->wait=LS_MS(125);
}
// Sample time + 1 while opening. The transport, seed and phrase stay untouched.
enum { LS_SEAL_MS=280, LS_ART_MS=1480, LS_OPEN_MS=2080 };
static void ls_opening_start(void){
    LS_View *v=&ls.v;
    if(v->opening||v->play||v->page||v->whites||v->reply||v->listening||ls.live||ls.cascade)return;
    if(ls.recTime||v->saveTime)return;
    ls_brush_begin(1);v->opening=1;
}
static void ls_opening_skip(void){
    if(!ls.v.opening)return;
    ls.v.opening=ls.cascade=0;
    if(ls.live)ls_live(0);
    ls.v.flash[0]=0;
}
static void ls_opening_tick(uint32_t frames){
    // A light pickup, a quicker pass through the middle, then let the last string ring.
    static const struct {uint16_t ms;uint8_t velocity;} notes[]={
        {140,48},{236,54},{314,61},{380,66},{436,68},{487,60},{542,53},{618,66},{953,0}
    };
    ls.v.opening+=frames;
    unsigned i=9-ls.cascade;
    if(ls.cascade){
        unsigned f=ls.brushForm;
        int bend=i&&i<8?(int)((i*(8-i))*(int)f/2):0;
        if(ls.v.opening>LS_MS(notes[i].ms+bend))
            ls_opening_note(i,notes[i].velocity);
    }
    if(ls.v.opening>LS_MS(LS_OPEN_MS))ls.v.opening=0;
}
static void ls_reply_step(void){
    LS_View *v=&ls.v;
    if(ls.cascade)return;
    if(!v->play||!v->now.answer||v->whites||!ls.n)return;
    if(ls.delay&&--ls.delay)return;
    if(ls.n<2||ls.echo>=ls.n){
        if(v->reply)ls_live(0);
        ls.n=v->listening=v->reply=0;
    }else{
        v->reply=1; v->listening=0;
        int k=ls.input[ls.n-1-ls.echo];
        if(ls.echo+1==ls.n)k=ls_move(k,-1);
        ls_live(k);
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
        else{
            if(v->bar==29){
                if(ls.renderOnce){
                    // Offline export finishes here. Live playback always continues.
                    ls_clear();v->play=0;v->step=v->length-1;v->done=1;return;
                }
                int held=ls.cascade&&ls.brushHeld;
                ls.passes++;
                if(v->playback==LS_ROAM)ls_regen();
                else if(v->playback==LS_NEXT_TITLE)ls_title(ls_wrap(v->now.id+1,LS_TITLES));
                else {ls_clear();ls.grid=0;ls.brushCount=0;ls_locate(0);}
                // A physical hold outlives an automatic restart. Re-evaluate
                // the register in case Next Theme selected another player.
                if(held){ls_brush_begin(0);ls_brush_tick(0);}
            }else{v->bar++;v->chapter=ls_section(v->bar);}
        }
    }
    if(!ls.loaded)ls_start_line();
    ls_phrase_step();
    ls.grid++;
}
static int ls_occupied(const LS_View *v){
    return v->pick&&((v->slots>>(v->pick-1))&1);
}
static const LS_Take *ls_choice(void){
    return ls_occupied(&ls.v)?&ls.book[ls.v.pick-1]:&ls.v.now;
}
static void ls_book_press(void){
    LS_View *v=&ls.v;
    if(v->saveTime)return;
    ls.entering=v->page!=L_BOOK;
    if(ls.entering){
        v->page=L_BOOK;v->confirm=0;v->toast=0;
        v->pick=1;
        while(v->pick<LS_PLACES&&ls_occupied(v))v->pick++;
        if(ls_occupied(v))v->pick=1;
    }
    v->saveTime=1;
}
static void ls_book_tap(void){
    LS_View *v=&ls.v;
    if(!v->saveTime)return;
    v->saveTime=0;
    if(ls.entering)return;
    if(ls_occupied(v)&&!v->confirm){v->confirm=1;return;}
    ls.book[v->pick-1]=v->now;
    v->slots|=1u<<(v->pick-1);
    v->savedSlot=v->pick;v->revision++;
    v->page=L_NORMAL;v->confirm=0;
    ls_tip(L_SAVED,v->pick);
}
static void ls_book_hold(void){
    LS_View *v=&ls.v;
    v->saveTime=0;v->confirm=0;
    if(!ls_occupied(v))return;
    LS_Take saved=*ls_choice();
    ls_change(saved);
    ls.random=saved.seed;
    v->page=L_NORMAL;
    ls_tip(L_RECALL,v->pick);
}
// REC in SAVE is a distinct tap, release, and fresh two-second hold.
// Only a foreground owner may acknowledge the request and discard RAM slots.
static void ls_reset_cancel(void){
    ls.v.reset=LS_IDLE;ls.v.resetTime=0;
}
static inline void ls_reset_finish(int ok,int error){
    ls_reset_cancel();
    if(ok){
        for(int i=0;i<LS_PLACES;i++)ls.book[i]=(LS_Take){0};
        ls.v.slots=ls.v.pick=ls.v.savedSlot=0;
        ls.v.revision++;
    }
    ls.v.page=L_NORMAL;
    ls_tip(ok?L_CLEARED:L_RESET_ERR,error);
    ls.v.toast=ok?LS_MS(3000):LS_MS(6000);
}
static void ls_tick(uint32_t frames){
    LS_View *r=&ls.v;
    if(r->reset&&r->reset!=LS_ERASE){
        r->resetTime+=frames;
        if(r->reset==LS_HOLD&&r->resetTime>=LS_MS(2000))r->reset=LS_ERASE;
        else if((r->reset==LS_TAP&&r->resetTime>=LS_MS(700))||
                (r->reset==LS_ASK&&r->resetTime>=LS_MS(10000)))ls_reset_cancel();
    }
    if(ls.v.saveTime&&(ls.v.saveTime+=frames)>LS_MS(700))ls_book_hold();
    LS_View *v=&ls.v;
    if(v->languageTime)v->languageTime=v->languageTime>frames?v->languageTime-frames:0;
    // Turning a knob cancels the reset timer in ls_wake.
    if(ls.fxTime&&(ls.fxTime+=frames)>LS_MS(700)){
        ls.fxTime=0;
        ls_fx_reset(&v->now);
        ls_tip(L_FX_RESET,0);
    }
    if(ls.ambTime&&(ls.ambTime+=frames)>LS_MS(700)){
        ls.ambTime=0;
        v->now.ambLevel=(v->now.ambLevel+1)%(LS_AMB_HIGH+1);
        ls_apply_ambience();
        ls_tip(L_AMB_LEVEL,0);
    }
    if(ls.homeTime&&(ls.homeTime+=frames)>LS_MS(700)){
        ls.homeTime=0;
        v->english^=1;
        if(v->homeArt){
            v->page=L_ART;
            v->languageTime=LS_MS(1050);
            v->homeArt=0;
        }
    }
    // REC starts at one so zero always means release has no work to do.
    if(ls.recTime&&(ls.recTime+=frames)>LS_MS(700)){
        ls.recTime=0;
        if(ls.hasPrev){ls_change(ls.previous);ls_tip(L_LAST,0);}
        else ls_tip(L_LAST,1);
    }
    if(v->toast){if(v->toast<=frames)v->toast=v->msg=0;else v->toast-=frames;}
    ls.blink+=frames;
    if(ls.blink>=1536){
        ls.blink-=1536;
        for(int t=0;t<4;t++)if(v->flash[t])v->flash[t]--;
    }
    if(v->opening){ls_opening_tick(frames);return;}
    if(ls.cascade)ls_brush_tick(frames);
    ls_fx_tick(frames);
    if(!v->play)return;
    ls.clock+=frames*v->now.bpm;
    if(ls.clock>=ls.interval){
        ls.clock-=ls.interval;
        ls_grid();
        // A tiny breath at either end, with a straight grid in Pulse.
        int breathe=v->now.palette!=2;
        ls.interval=LS_UNIT+((breathe&&v->play)?
            (v->step==0||v->step+2>=v->length?30000:-4400):0);
    }
    ls_perform_block();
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
static void ls_play_key(int j,int down,int pitch,int velocity){
    LS_View *v=&ls.v;
    if(down){
        if(v->reply||ls.cascade)ls.n=v->reply=ls.cascade=ls.brushHeld=0;
#if BOARD_SMK37
        ls.heldVelocity[j]=velocity;
#endif
        ls.heldKey[j]=pitch; ls.lastWhite=j;v->whites|=(LS_Keys)1<<j;
        ls_live_velocity(pitch,velocity);
        if(v->now.answer&&v->play){
            if(ls.n==8){for(int n=1;n<8;n++)ls.input[n-1]=ls.input[n];ls.n--;}
            ls.input[ls.n++]=pitch;ls.echo=0;v->listening=1;
        }
    }else if(v->whites>>j&1){
        v->whites&=~((LS_Keys)1<<j);
        if(v->whites&&j==ls.lastWhite){
            for(int n=LS_KEY_COUNT-1;n>=0;n--)if(v->whites>>n&1){
                ls.lastWhite=n;
#if BOARD_SMK37
                ls_live_velocity(ls.heldKey[n],ls.heldVelocity[n]);
#else
                ls_live(ls.heldKey[n]);
#endif
                break;
            }
        }else if(!v->whites){ls_live(0);v->flash[0]=0;ls.delay=4;}
    }
}
static void ls_pad(int k,int down){
    LS_View *v=&ls.v;
    if(k<0||k>=27)return;
    if(v->reset&&down){ls_reset_cancel();return;}
    if(down){ls_wake();ls_opening_skip();}
    for(int j=0;j<11;j++)if(k==ls_black[j]){
        if(!down){if(j==10)ls_brush_release();return;}
        if(v->page==L_BOOK)return;
        if(j<5)ls_seek(ls_cut[j]);
        else if(j<10)ls_mute(j-5);
        else if(!v->whites&&!ls.brushHeld){
            ls.n=v->reply=v->listening=0;
            ls_brush_begin(0);ls_brush_tick(0);
            ls_tip(L_CASCADE,0);
        }
        return;
    }
    int j=0;
    while(j<16&&ls_white[j]!=k)j++;
    if(j==16||(down&&v->page==L_BOOK))return;
    ls_play_key(j,down,ls_white_pitch(v,j),97);
}
// Keep the score's exact recommended value on its nearest detent. Moving
// one notch away and back recovers the same take, including its QR code.
static void ls_arrange_knob(int i,int pos){
    LS_Take *c=&ls.v.now;
    const LS_Preset *p=ls_preset();
    int original=i==0?(c->id?70:25):i==1?p->density:i==2?p->variation:p->ornament;
    pos=ls_bound(pos,0,20);
    c->knob[i]=pos==(original+2)/5?original:5*pos;
}
static void ls_turn(int encoder,int delta){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    if(!delta||encoder<0||encoder>6)return;
    if(v->reset){ls_reset_cancel();return;}
    ls_wake();ls_opening_skip();
    delta=ls_bound(delta,-64,64);
    if(v->page==L_BOOK)return;
    if(!encoder){
        c->bpm=ls_bound(c->bpm+delta,40,160);ls_tip(L_TEMPO,0);
    }else if(encoder==1){
        int newPal=ls_wrap(c->palette+delta,3);
        ls_clear();ls.grid=0;c->palette=newPal;
        ls_arrange();ls_patch_all();ls_locate(v->bar);
    }else if(encoder==2){
        int id=ls_wrap((v->queuedId<0?c->id:v->queuedId)+delta,LS_TITLES);
        if(!v->play)ls_title(id);
        else {v->queuedBar=-1;v->queuedId=id==c->id?-1:id;}
        v->toast=0;
    }else{
        int i=encoder-3;
        if(v->page==L_SPACE){
            ls_fx_turn(c,i,delta);
        }else if(v->page==L_PATCH){
            ls_choose_part(i,delta);
        }else if(v->page==L_MIX){
            c->level[i]=ls_bound(c->level[i]+2*delta,0,127);
            ls_volume(i,c->level[i]);
        }else{
            ls_arrange_knob(i,(c->knob[i]+2)/5+delta);
        }
        v->selected=i;ls_tip(L_KNOB,0);
    }
}
static void ls_button(int b,int down){
    LS_View *v=&ls.v;
    if(v->reset){
        if(b==L_REC){
            if(!down&&v->reset==LS_TAP){v->reset=LS_ASK;v->resetTime=0;}
            else if(down&&v->reset==LS_ASK){v->reset=LS_HOLD;v->resetTime=0;}
            else if(!down&&v->reset==LS_HOLD)ls_reset_cancel();
            return;
        }
        if(down){ls_reset_cancel();return;}
    }
    if(down&&b==L_REC&&v->page==L_BOOK){
        int ready=!v->play&&!ls.homeTime&&!v->saveTime&&!v->whites&&!ls.cascade;
        v->saveTime=v->confirm=ls.recTime=0;
        if(ready){v->reset=LS_TAP;v->resetTime=0;}
        return;
    }
    if(!down){
        if(b==L_LFO&&ls.ambTime){
            ls.ambTime=0;
            v->now.ambient=(v->now.ambient+1)%LS_AMBIENCES;
            ls_apply_ambience();
            ls_tip(L_AMB,v->now.ambient);
        }
        if(b==L_FX)ls.fxTime=0;
        if(b==L_HOME&&ls.homeTime){
#if BOARD_SMK37
            if(v->page==L_HELP&&!v->padGuide)v->padGuide=1;
            else{
                v->padGuide=0;
                v->page=v->homeArt?L_HELP:L_ART;
            }
#else
            v->page=v->homeArt?L_HELP:L_ART;
#endif
            v->toast=0;v->queuedId=v->queuedBar=-1;
            ls_home_cancel();
        }
        if(b==L_SAVE)ls_book_tap();
        if(b==L_REC&&ls.recTime){
            ls.recTime=0;
            ls_regen();
        }
        return;
    }
    ls_opening_skip();
    if(b!=L_LFO)ls.ambTime=0;
    if(b!=L_FX)ls.fxTime=0;
    if(b!=L_REC)ls.recTime=0;
    if(b!=L_SAVE)v->saveTime=v->confirm=0;
    if(b==L_HOME){
        // Capture the auto-faded view before this input resets the idle timer.
        v->homeArt=v->page==L_ART||(v->page==L_NORMAL&&ls_art_visible);
        ls.homeTime=1;
        return;
    }
    if(b==L_ARP){
        ls_home_cancel();
        // Freeze the share at key-down. The transport and any pending title
        // change keep running while the phone focuses on this code.
        if(v->page==L_SHARE)v->page=v->shareReturn;
        else{
            v->shareReturn=v->page;
            ls_pack(&v->shared,v->page==L_BOOK?ls_choice():&v->now);
            v->page=L_SHARE;
        }
        v->toast=v->confirm=0;
        ls_art_visible=0;
        return;
    }
    ls_wake();
    if(b==L_GLO||b==L_EDIT){
        v->page=b==L_GLO?L_NORMAL:v->page==L_MIX?L_PATCH:L_MIX;
        v->toast=0;
        return;
    }
    if(b==L_SAVE){ls_book_press();return;}
    if(v->page==L_BOOK&&b!=L_PLAY){
        if(b==L_DOWN||b==L_UP)v->pick=1+ls_wrap(v->pick-1+(b==L_DOWN?-1:1),LS_PLACES);
        return;
    }
    switch(b){
    case L_FX:
        v->page=L_SPACE;v->toast=0;
        ls.fxTime=1;
        break;
    case L_LFO:ls.ambTime=1;break; // release changes scene, hold changes level only
    case L_SCL:
        v->now.answer^=1;
        if(v->reply)ls_live(0);
        v->reply=v->listening=ls.n=0;
        ls_tip(L_RESPONSE,v->now.answer);break;
    case L_ENV:
        v->now.parts=v->now.parts%4+1;
        v->now.muted&=(1<<v->now.parts)-1;
        for(int i=v->now.parts;i<4;i++)ls_quiet(i);
        if(v->lead>=v->now.parts)v->lead=0;
        ls_tip(L_SIZE,v->now.parts);break;
    case L_SEQ:v->playback=(v->playback+1)%LS_PLAYBACK_COUNT;ls_tip(L_FLOW,v->playback);break;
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
    case L_REC:if(!ls.recTime)ls.recTime=1;break;
    case L_DOWN:case L_UP:
        v->oct=ls_bound(v->oct+(b==L_DOWN?-1:1),-1,1);ls_tip(L_OCT,v->oct+1);break;
    }
}
static int ls_read_slot(LS_Take *c,const LS_Slot *slot){
    if(!ls_unpack(c,slot)||!ls_has_title(c->id)||
       c->palette>=LS_TEXTURES||c->ambient>=LS_AMBIENCES)return 0;
    for(int j=0;j<4;j++)if(ls_option_index(c,j)<0)return 0;
    return 1;
}
static int ls_restore_book(const LS_Book *book){
    LS_Take decoded[LS_PLACES]={{0}};
    if(book->mask>255)return 0;
    for(int i=0;i<LS_PLACES;i++){
        if(book->mask>>i&1){
            if(!ls_read_slot(&decoded[i],&book->slot[i]))return 0;
        }else{
            for(unsigned j=0;j<LS_SLOT_BYTES;j++)if(book->slot[i].bytes[j])return 0;
        }
    }
    ls.v.slots=book->mask;
    for(int i=0;i<LS_PLACES;i++)ls.book[i]=decoded[i];
    return 1;
}
static void ls_copy_book(LS_Book *book){
    book->mask=ls.v.slots;
    for(int i=0;i<LS_PLACES;i++){
        if(book->mask>>i&1)ls_pack(&book->slot[i],&ls.book[i]);
        else book->slot[i]=(LS_Slot){{0}};
    }
}
static void ls_init(uint32_t seed,uint32_t mode){
    static const LS_Player blank;ls=blank;ls_art_visible=0;
    ls.random=seed;ls.v.now.seed=seed;ls.v.now.answer=1;ls.v.now.ambLevel=LS_AMB_HIGH;
    if(!ls_valid_mode(mode)||!ls_has_title(ls_mode_title(mode)))mode=ls_mode(0,ls_default[0],LS_ROAM,1);
    ls.v.english=!!(mode&LS_ENGLISH);
    ls.v.playback=ls_playback(mode);
    ls_defaults(ls_mode_title(mode),ls_mode_palette(mode));
    ls_patch_all();ls_locate(0);
}
static uint32_t ls_lamps(const LS_View *v){
    uint32_t keys=1u<<ls_black[v->chapter];
    for(int i=0;i<4;i++)if(i<v->now.parts&&!(v->now.muted>>i&1))keys|=1u<<ls_black[i+5];
    // Keep the sweep visible even if the ensemble melody moved to another part.
    if(v->brushKey)return keys|(1u<<ls_white[v->brushKey]);
    for(int j=0;j<16;j++){
        int lit=v->whites?(int)(v->whites>>j&1):
            v->flash[v->lead]>6&&ls_white_pitch(v,j)==v->note[v->lead];
        if(lit)keys|=1u<<ls_white[j];
    }
    return keys;
}
static uint32_t ls_buttons(const LS_View *v){
    return ((v->page==L_SPACE)<<L_FX)|(v->now.answer<<L_SCL)|((v->now.ambient!=0)<<L_LFO)|
        ((v->page==L_MIX||v->page==L_PATCH)<<L_EDIT)|
        ((v->page==L_NORMAL)<<L_GLO)|((v->page==L_HELP)<<L_HOME)|
        ((v->reset>=LS_ASK)<<L_REC)|((v->page==L_BOOK)<<7)|((v->page==L_SHARE)<<L_ARP)|((v->playback!=LS_REPEAT)<<9)|(v->play<<10)|
        ((v->oct<0||v->page==L_BOOK)<<12)|((v->oct>0||v->page==L_BOOK)<<13);
}
