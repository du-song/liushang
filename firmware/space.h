// SPDX-License-Identifier: AGPL-3.0-only
// Control-rate score for SiZhu's existing buses. No audio buffers, time of
// day, or draws from the note generator. UI helpers read only a snapshot.
enum { LS_ROOM, LS_SIZE, LS_ECHO, LS_SHIM };
typedef struct {uint8_t size,echo,glint;} LS_Room;
static const LS_Room ls_rooms[]={
    {78,17,0}, {69,12,0}, {61,14,0}, {91,18,0}, // cups, plum, dialogue, geese
    {70,10,0}, {96,12,4}, {86,14,0}, {91,21,0}, // night, moon, border, water
    {54,28,0}, {99,16,6}, {66,17,0}, {106,13,7},// wine, mist, blade, chant
    {83,17,0}, {51,14,0}, {82,15,0}, {86,23,0}  // west, snow, dusk, dance
};
_Static_assert(sizeof ls_rooms/sizeof *ls_rooms==LS_TITLES,"space score");
static const uint8_t ls_fx_steps[4][LS_FX_STEPS]={
    {0,19,35,50,65,85,112}, {14,30,53,74,90,105,122},
    {0,9,18,28,40,57,82}, {0,4,10,24,38,53,70}
};
static int ls_fx_base(const LS_Take *c,int i){
    if(c->fx[i])return ls_fx_steps[i][c->fx[i]-1];
    const LS_Room *r=ls_rooms+c->id;
    int drone=c->palette==1,pulse=c->palette==2;
    switch(i){
    case LS_ROOM:return ls_sets[c->id*3+c->palette].space;
    case LS_SIZE:return drone?(r->size<90?90:r->size):pulse&&r->size>88?80:r->size;
    case LS_ECHO:return pulse?r->echo+3:drone?12:r->echo;
    default:return drone?(r->glint?r->glint:3):0;
    }
}
static void ls_fx_reset(LS_Take *c){
    for(int i=0;i<4;i++)c->fx[i]=0;
}
static int ls_fx_position(const LS_Take *c,int i){
    const int last=LS_FX_STEPS-1;
    if(c->fx[i])return (c->fx[i]-1)*100/last;
    int base=ls_fx_base(c,i);
    const uint8_t *values=ls_fx_steps[i];
    for(int j=1;j<=last;j++)if(base<=values[j]){
        int width=values[j]-values[j-1];
        return ls_bound(100*((j-1)*width+base-values[j-1])/(width*last),0,100);
    }
    return 100;
}
static void ls_fx_set(LS_Take *c,int i,int step){
    if(step&&!ls_custom_fx(c)){
        // Put a non-grid imported setting on the same detents as the
        // instrument, before playback and serialization can diverge.
        for(int j=0;j<4;j++)c->knob[j]=ls_knob_value(j,ls_knob_code(j,c->knob[j]));
    }
    c->fx[i]=step;
}
static void ls_fx_turn(LS_Take *c,int i,int delta){
    int n=LS_FX_STEPS,step=c->fx[i];
    if(!step){
        // First detent goes to the adjacent value in the requested direction.
        int base=ls_fx_base(c,i);
        if(delta>0)while(step<n&&ls_fx_steps[i][step]<=base)step++;
        else{step=1;while(step<=n&&ls_fx_steps[i][step-1]<base)step++;}
    }
    ls_fx_set(c,i,ls_bound(step+delta,1,n));
}
static int ls_glide(int now,int target,int rate){
    return now+ls_bound(target-now,-rate,rate);
}
static void ls_fx_apply(const LS_Bus *s);
static void ls_fx_tick(uint32_t frames){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    LS_Bus *s=&ls.bus;
    // One control update per 256 samples, also while stopped for live keys.
    ls.fxClock+=frames;
    if(ls.fxClock<256&&s->bpm)return;
    ls.fxClock&=255;
    int first=!s->bpm;
    int drone=c->palette==1,pulse=c->palette==2;
    int live=ls.cascade||v->whites||v->reply;
    int active=v->play&&ls.loaded;
    int cadence=active&&ls.idx==ls.line.count;
    int rise=active?(v->bar<3?-2:v->bar<9?0:v->bar<18?1:v->bar<24?2:v->bar<27?0:-2):0;
    int wave=active?ls_roll(0,173):50;
    int space=ls_fx_base(c,LS_ROOM),echo=ls_fx_base(c,LS_ECHO);
    int size=ls_fx_base(c,LS_SIZE),shim=ls_fx_base(c,LS_SHIM);
    if(!c->fx[LS_SIZE]){
        int span=c->id==7?8:drone?4:pulse?2:5;
        size=ls_bound(size+rise*span+wave/25-2,32,115);
    }
    if(!c->fx[LS_SHIM]){
        // SHIM is on the master. Leave exposed bass and the last cadence alone.
        int air=ls.sounding[2]||ls.sounding[3]||ls.sounding[0]>=60;
        if(!active||!air||v->bar>=27||rise<0||(!cadence&&wave>32))shim=0;
    }
    // Integrate attack density. On release let the final string ring into
    // the space while the preceding echoes decay at limited feedback.
    if(ls.pressure)ls.pressure--;
    int busy=ls.brushHeld?ls.pressure:0;
    for(int t=0;t<4;t++){
        int front=t==v->lead,hand=!t&&live;
        int low=(drone&&t==1)||(pulse&&t==2),drum=pulse&&t==3;
        int depth=drum?19:low?26:hand?(v->reply?110:84):front?79:drone?108:99;
        int repeat=low||drum?0:hand?96:front?65:36;
        if(!c->fx[LS_ROOM]&&!low&&!drum){
            depth+=rise*(pulse?2:5);
            if(cadence&&front&&!hand)depth+=pulse?8:24;
        }
        if(!c->fx[LS_ECHO]&&!hand&&!low&&!drum){
            if(pulse){
                // Leave holes in the pulse. A throw on a selected offbeat
                // or final stroke, never another delay line on the drum.
                int accent=(v->step&3)==(c->id==8?3:2);
                repeat=cadence&&front?88:accent&&wave<65?80:18;
            }else if(drone)repeat=front?44:22;
            else repeat=front&&cadence?110:front?35:25;
        }
        if(hand){
            depth-=busy/2;repeat-=busy;
            if(ls.cascade&&!ls.brushHeld&&ls.cascade==1){depth+=22;repeat+=12;}
        }
        int rev=ls_bound(space*depth/100,0,127);
        int dly=ls_bound(echo*repeat/100,0,127);
        s->rev[t]=first?rev:ls_glide(s->rev[t],rev,2);
        s->dly[t]=first?dly:ls_glide(s->dly[t],dly,2);
    }
    s->size=first?size:ls_glide(s->size,size,1);
    s->shim=first?shim:ls_glide(s->shim,shim,1);
    s->feedback=ls_bound(36+echo/3-busy/4,20,64);
    // SiZhu division IDs: 1/8 dotted, 1/16, 1/8 triplet and straight 1/8.
    int div=pulse?(c->id==8?10:c->id==10?2:c->id==15?4:1):1;
    // Fade the return before moving the delay tap when SELECT changes tempo.
    if(!first&&(s->bpm!=c->bpm||s->div!=div)){
        s->mix=ls_glide(s->mix,0,18);
        if(!s->mix){s->bpm=c->bpm;s->div=div;}
    }else{
        s->div=div;s->bpm=c->bpm;
        s->mix=first?90:ls_glide(s->mix,90,12);
    }
    ls_fx_apply(s);
}
