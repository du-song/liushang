// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Look ahead in the selected score, without running a second player. Both
// candidates lie two or three lines beyond the start of the preparation.
// Reconstruct the same decision from any point in that window on a seek.
enum { LS_GATHER, LS_CLEAR_SPACE, LS_FLOAT, LS_RECEDE };
typedef struct {
    uint8_t goal,remaining,shape;
    int8_t weight,slope,support;
} LS_Direction;
static LS_Direction ls_direction;

static int ls_prominence(int bar){
    const LS_Line *line=&ls_lines[ls_source(bar)*30+bar];
    const LS_Note *notes=ls_head+line->index;
    int peak=notes[0].key;
    for(int j=1;j<line->count;j++)if(notes[j].key>peak)peak=notes[j].key;
    // A ringing first attack, high crest or close succession of notes.
    return notes[0].velocity/3+peak+2*(notes[0].b-notes[0].a)
        +32*line->count/line->length;
}
static void ls_anticipate(void){
    // Lead, within-line inflection, accompaniment. Indexed by lines left.
    static const int8_t motion[][4][3]={
        {{  8,-5, 12},{  3, 5,  4},{ -3, 5, -4},{-7, 3,-10}},
        {{  9,-3,  8},{-10,-7,-19},{ -1,-4, -7},{ 3,-2,  0}},
        {{ -3, 4, -9},{ -8,-4,-16},{ -4, 1, -8},{ 1,-2, -4}},
        {{ -8,-5, -9},{ -4,-5, -7},{ -1,-3, -5},{ 2,-2, -1}}
    };
    const LS_Take *c=&ls.v.now;
    int b=ls.v.bar,id=c->knob[0]?c->id:0,arc=ls_reading.arc;
    int strength=ls_bound(c->knob[2]*3,0,100);
    ls_direction=(LS_Direction){0};
    if(!strength)return;
    int start,goal,shape=LS_GATHER;
    if(b<=3){start=0;goal=3;}
    else if(b<=7&&arc==LS_TWO_WAVES){start=4;goal=0;}
    else if(b>=10&&b<=13&&(id==1||id==12)){
        start=10;goal=13;shape=LS_CLEAR_SPACE;
    }else if(b>=11&&b<=14&&arc==LS_EARLY&&id!=1&&id!=12){
        start=11;goal=0;
    }else if(b>=15&&b<=18){
        start=15;goal=18;
        if(arc==LS_SUSPENDED||id==9)shape=LS_FLOAT;
        else if(arc==LS_EARLY)shape=LS_RECEDE;
        else if(id==10||id==8||ls_preview())shape=LS_CLEAR_SPACE;
    }else if(b>=21&&b<=24){
        start=21;goal=24;shape=arc==LS_SUSPENDED?LS_GATHER:LS_CLEAR_SPACE;
    }else if(b>=26){start=26;goal=29;shape=LS_RECEDE;}
    else return;
    if(!goal)goal=start+2+(ls_prominence(start+3)>ls_prominence(start+2));
    if(b>goal)return;
    const LS_Line *arrival=&ls_lines[ls_source(goal)*30+goal];
    const LS_Note *first=ls_head+arrival->index;
    // A held entrance needs more room than a pickup into running notes.
    int held=first->b-first->a>=4;
    if(shape==LS_GATHER&&held&&start&&goal!=24&&id!=7)shape=LS_CLEAR_SPACE;
    int left=goal-b;
    const int8_t *step=motion[shape][left];
    int room=left==1?(held?5:0)+(arrival->lead!=ls.v.lead?3:0):0;
    ls_direction=(LS_Direction){goal,left,shape,step[0]*strength/100,
        step[1]*strength/100,(step[2]-room)*strength/100};
    ls_reading.ornament+=ls_direction.support/2;
}
// Keep the crest of the current line distinct from its eventual destination.
static int ls_inflection(int at,int count){
    int rise=ls_direction.slope;
    return ls_direction.weight+(count>1?rise*(2*at-count+1)/(count-1):0);
}
