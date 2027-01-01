// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Short-term memory for a single reading. Each line can be a source OR a
// response. The intervals between calls differ by title. No response feeds
// another response and no scheduled note or absolute pitch is stored.
enum { LS_MIRROR, LS_SETTLE, LS_CLIMB, LS_DWELL, LS_RUSH, LS_SWAY, LS_TURN, LS_FAINT };
typedef struct {uint8_t call,reply,first,second,weight;} LS_Rule;
#define PAIR(a,b,x,y,w) {a,b,LS_##x,LS_##y,w}
// Zero-based phrase numbers. Weights are percentages for the first option.
// The alternate is decided once per pair, never once per note.
static const LS_Rule ls_rules[][5]={
    // Free flow: let the direction wander, then answer more quietly.
    {PAIR(2,6,TURN,CLIMB,50),PAIR(7,10,MIRROR,SWAY,60),PAIR(11,16,DWELL,RUSH,50),
     PAIR(18,21,CLIMB,TURN,50),PAIR(23,27,FAINT,SETTLE,65)},
    // Plum: a high reflection, a longer second inflection, a distant last one.
    {PAIR(3,6,CLIMB,MIRROR,80),PAIR(8,11,TURN,FAINT,65),PAIR(13,15,DWELL,CLIMB,70),
     PAIR(16,20,MIRROR,TURN,55),PAIR(24,27,FAINT,SETTLE,85)},
    // Fisher and woodcutter: delayed answers across the two chairs.
    {PAIR(4,6,MIRROR,TURN,85),PAIR(8,12,TURN,MIRROR,65),PAIR(13,16,MIRROR,DWELL,75),
     PAIR(18,21,TURN,CLIMB,65),PAIR(24,26,SETTLE,MIRROR,75)},
    // Geese: separate two high calls, descend by stages.
    {PAIR(2,7,FAINT,CLIMB,55),PAIR(8,11,CLIMB,DWELL,80),PAIR(12,16,CLIMB,TURN,65),
     PAIR(18,22,SETTLE,MIRROR,80),PAIR(24,28,FAINT,SETTLE,80)},
    // Evening: leave space around the unaccompanied lines.
    {PAIR(2,5,DWELL,FAINT,70),PAIR(6,11,FAINT,TURN,80),PAIR(12,15,DWELL,SETTLE,70),
     PAIR(16,20,TURN,DWELL,55),PAIR(23,26,FAINT,DWELL,80)},
    // Autumn moon: longer spans, with a single rising reflection.
    {PAIR(1,5,FAINT,DWELL,60),PAIR(6,10,DWELL,TURN,80),PAIR(11,15,CLIMB,MIRROR,65),
     PAIR(17,22,DWELL,SETTLE,70),PAIR(24,27,SETTLE,FAINT,65)},
    // Frontier: sigh, restrained rise, descending response to the high bow.
    {PAIR(3,5,SETTLE,DWELL,85),PAIR(7,11,SETTLE,MIRROR,70),PAIR(12,16,CLIMB,DWELL,75),
     PAIR(18,20,MIRROR,SETTLE,70),PAIR(22,27,SETTLE,FAINT,85)},
    // Water: successive compressions below each crest, then broaden.
    {PAIR(2,6,TURN,RUSH,55),PAIR(7,10,RUSH,CLIMB,70),PAIR(12,15,CLIMB,RUSH,55),
     PAIR(16,20,RUSH,TURN,80),PAIR(22,25,DWELL,SETTLE,70)},
    // Wine: tilt away from the beat, straighten for the last pour.
    {PAIR(3,5,SWAY,TURN,85),PAIR(6,10,TURN,SWAY,60),PAIR(11,14,SWAY,RUSH,75),
     PAIR(16,19,RUSH,SWAY,60),PAIR(20,25,SETTLE,SWAY,70)},
    // Mist: slow changes above a stationary pedal.
    {PAIR(1,6,DWELL,FAINT,80),PAIR(7,11,FAINT,TURN,75),PAIR(12,17,CLIMB,DWELL,60),
     PAIR(18,21,DWELL,MIRROR,60),PAIR(22,27,FAINT,DWELL,85)},
    // Guangling: a challenge in the middle register and a clipped reply.
    {PAIR(2,5,MIRROR,CLIMB,80),PAIR(7,10,RUSH,TURN,75),PAIR(11,16,CLIMB,RUSH,75),
     PAIR(17,20,RUSH,MIRROR,80),PAIR(21,25,TURN,SETTLE,65)},
    // Chant: curl back before the bell. The bell and pedal are independent.
    {PAIR(2,6,TURN,SETTLE,75),PAIR(8,12,SETTLE,DWELL,70),PAIR(14,17,TURN,DWELL,80),
     PAIR(18,21,SETTLE,TURN,65),PAIR(22,26,FAINT,SETTLE,70)},
    // Farewell: extend the ends of verses, shorten the last response.
    {PAIR(3,5,DWELL,SETTLE,85),PAIR(6,10,TURN,FAINT,60),PAIR(13,15,DWELL,CLIMB,85),
     PAIR(16,21,SETTLE,MIRROR,75),PAIR(24,26,FAINT,SETTLE,85)},
    // Spring snow: spring upward, turn, then displace the accent.
    {PAIR(2,4,CLIMB,SWAY,75),PAIR(5,9,SWAY,TURN,75),PAIR(10,14,TURN,CLIMB,65),
     PAIR(16,19,RUSH,SWAY,80),PAIR(22,26,SWAY,FAINT,65)},
    // Sunset: pass the upper turn to the next soloist, leaving landings alone.
    {PAIR(2,5,DWELL,TURN,68),PAIR(6,10,MIRROR,FAINT,60),PAIR(11,14,CLIMB,SWAY,65),
     PAIR(16,20,RUSH,TURN,66),PAIR(23,26,SETTLE,DWELL,80)},
    // Sacred Dance: move the weight of a stroke before the drum replies.
    {PAIR(1,4,SWAY,FAINT,60),PAIR(5,9,TURN,SETTLE,75),PAIR(10,13,SWAY,CLIMB,65),
     PAIR(15,19,RUSH,SWAY,72),PAIR(21,25,DWELL,FAINT,78)}
};
#undef PAIR
_Static_assert(sizeof ls_rules/sizeof *ls_rules==LS_TITLES,"each title needs phrase rules");

static int ls_sign(int x){return (x>0)-(x<0);}
// At a jump reconstruct just the source, without advancing any clocks or
// playing it. Samples start after the entry, so a linked first note is never
// needed to reconstruct the shape of a wave or a question.
static void ls_prepare_line(void){
    LS_View *v=&ls.v;
    int source=ls_source(v->bar);
    ls.line=ls_lines[source*30+v->bar];
    ls_contour();
    ls_phrase_rhythm();
    ls_link(source/3);
    v->lead=ls_chair(source/3,source%3,ls.line.lead);
    ls_reading.pivot=0;
}
static void ls_capture_shape(const LS_Rule *rule){
    LS_Memory *m=&ls.memory;
    LS_Note *line=ls_reading.notes;
    int count=ls.line.count;
    if(count<3){m->reply=0;return;}
    int start=count==3?0:1+ls_roll(0,112)%(count-3);
    int a=ls_pitch(start),b=ls_pitch(start+1),c=ls_pitch(start+2);
    line+=start;
    m->rise=ls_sign(b-a);
    m->fall=ls_sign(c-b);
    m->swing=ls_sign(2*line[1].a-line[0].a-line[2].a);
    m->stress=ls_bound((2*line[1].velocity-line[0].velocity-line[2].velocity)/4,-6,6);
    m->reply=rule->reply;
}
// Move at most one inner attack by one tick, retaining the gap on
// either side. Leave pulse downbeats and continuous fast runs intact.
static void ls_bend_time(LS_Note *e,int shift){
    if(!shift||(ls.v.now.palette==2&&e->a%4==0))return;
    int at=ls_bound(e->a+shift,e[-1].a+1,e[1].a-1);
    int delta=at-e->a;
    e[-1].b=ls_bound(e[-1].b+delta,e[-1].a+1,at);
    e->a=at;
    e->b=ls_bound(e->b,at+1,e[1].a);
}
// Keep the shape local. Never reach across an octave boundary to satisfy
// an interval. The next line still starts on its own written pitch.
static int ls_inflect(int k,int before,int after,int direction){
    const uint8_t *range=ls_range[ls.v.now.patch[ls.v.lead]];
    if(ls_sign(k-before)==direction)return k;
    int step=direction?direction:ls_sign(before-k);
    int best=k;
    for(int i=1;i<=2;i++){
        int t=ls_move(k,step*i);
        if(t<range[0]||t>range[1]||t-before>7||before-t>7||
           t-after>7||after-t>7||(t==before&&t==after))break;
        if(!direction&&ls_sign(before-t)==-step)break;
        best=t;
        if(ls_sign(t-before)==direction)break;
    }
    return best;
}
static void ls_respond(const LS_Rule *rule,unsigned draw){
    LS_Reading *d=&ls_reading;
    LS_Memory *m=&ls.memory;
    const LS_Take *c=&ls.v.now;
    int n=ls.line.count,b=ls.v.bar;
    if(m->reply!=b||n<3||ls_subject(c->id,b)||b==29)return;
    int op=(int)((draw>>8)%100)<rule->weight?rule->first:rule->second;
    int lo=c->id==10&&ls_double_strike(b)?2:1;
    if(lo>n-2)return;
    int j=lo+(int)((draw>>16)%(n-1-lo));
    if(op==LS_FAINT||op==LS_DWELL||op==LS_SETTLE)j=n-2;
    int dir=m->rise?m->rise:-m->fall;
    if(!dir)dir=(draw&1)?1:-1;
    int shift=m->swing,accent=m->stress,step=dir,tail=m->fall;
    switch(op){
    case LS_MIRROR: step=-dir;tail=-tail;shift=-shift;accent+=6;break;
    case LS_SETTLE: step=-1;tail=0;shift=-1;accent-=6;break;
    case LS_CLIMB: step=1;tail=dir;accent+=8;break;
    case LS_DWELL: shift=-1;accent+=3;break;
    case LS_RUSH: shift=1;step=m->fall?m->fall:dir;tail=dir;accent+=9;break;
    case LS_SWAY: shift=shift?-shift:dir;accent+=11;break;
    case LS_TURN: step=m->fall?-m->fall:-dir;tail=-dir;shift=-shift;accent+=4;break;
    case LS_FAINT: shift=1;accent-=12;break;
    }
    LS_Note *e=d->notes+j;
    ls_bend_time(e,shift);
    // The response keeps its own entry, landing, tessitura and duration.
    // Preserve the score's neighbours when a step would widen a large leap.
    int k=ls_pitch(j),back=ls_pitch(j-1),next=ls_pitch(j+1);
    d->pitch=ls_inflect(k,back,next,step);
    d->tail=0;
    if(j+2<n){
        d->tail=ls_inflect(next,d->pitch,ls_pitch(j+2),tail);
        e[1].velocity=ls_bound(e[1].velocity+accent/2-4,12,120);
    }
    d->pivot=j;
    e->velocity=ls_bound(e->velocity+accent,12,120);
    if(op==LS_FAINT||op==LS_SETTLE||op==LS_DWELL)e->b=e[1].a;
    if(op==LS_FAINT)e[-1].velocity=ls_bound(e[-1].velocity-5,12,120);
    if(op==LS_RUSH||op==LS_SWAY)
        e[-1].velocity=ls_bound(e[-1].velocity-6,12,120);
    d->response=op+1;
}
static void ls_develop(void){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int id=c->knob[0]?c->id:0,b=v->bar;
    const LS_Rule *rule=0;
    unsigned draw=0;
    if(c->knob[2]){
        for(int i=0;i<5;i++){
            const LS_Rule *r=&ls_rules[id][i];
            if(r->call!=b&&r->reply!=b)continue;
            draw=ls_hash(c->seed+id*379u+i*131u+0x1af8a51u);
            // A low variation setting fades out responses. Even at maximum
            // some calls are left unanswered. One characteristic exchange
            // remains dependable at ordinary settings.
            int chance=i==2?100:ls_bound(50+c->knob[2]*2/3,0,92);
            if((int)(draw%100)<ls_bound(c->knob[2]*4,0,chance))rule=r;
            break;
        }
    }
    if(rule&&rule->reply==b&&ls.memory.reply!=b){
        v->bar=rule->call;v->chapter=ls_section(v->bar);
        ls_prepare_line();ls_capture_shape(rule);
        v->bar=b;v->chapter=ls_section(b);
    }
    ls_prepare_line();
    ls_reading.response=0;
    if(rule&&b==rule->call)ls_capture_shape(rule);
    if(rule&&b==rule->reply)ls_respond(rule,draw);
    if(ls.memory.reply<=b)ls.memory.reply=0;
}
