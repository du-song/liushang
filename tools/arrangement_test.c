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
    ls_init(seed,ls_mode(title,palette,LS_REPEAT,0));
    ls.renderOnce=1;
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
        if(palette==1&&density&&(title==9||title==11)){
            assert(v->lead!=1);
            assert(key[1]==(v->bar<(title==9?28:29)?41:0));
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
    if(palette==1&&density&&(title==9||title==11))assert(attacks==1);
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
    ls_button(L_EDIT,1);ls_button(L_EDIT,1);ls_turn(4,-1);ls_button(L_GLO,1);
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
// Count real key-ons, not decisions in the arranger. Endpoints and role
// changes must also work when playback starts in a later chapter.
static void roles(int id,int palette,uint32_t seed){
    begin(id,palette,seed);
    int events[30][4]={{0}},first[30]={0},sync=0,apart=0,solo=0,one=0;
    int brushes=0,turns=0;
    while(ls.v.play){
        advance();
        LS_View *v=&ls.v;
        if(!v->play)break;
        int b=v->bar;
        for(int t=0;t<4;t++)if(t!=v->lead&&attack[t]){
            events[b][t]++;
            if(!v->step&&attack[v->lead])first[b]++;
            if(id==10&&b==9&&t==3)assert(v->length-v->step<=7);
            if(id==1&&b==24)
                assert(v->step>ls_phrase_notes()[ls.line.count-1].a);
        }
        if(id==12&&(b==3||b==4||b==13||b==24||b==25))
            assert(v->lead==(b==4||b==13||b==25));
        if(v->chapter==3&&id==7&&!v->step){
            int turn=ls.turn;
            assert(turn<ls.line.count);
            const LS_Note *e=ls_phrase_notes()+turn;
            if(ls.brush){assert(turn+2<ls.line.count&&e[2].a-e[0].a<=3);brushes++;}
            else {assert(e->b-e->a>=2);turns++;}
        }
        if(palette==2&&b>=3&&b<24&&attack[3]&&!((ls.grid-1)%(id==8?8:14))){
            if(attack[2])sync++;else apart++;
        }
    }
    for(int b=3;b<24;b++){
        int n=0;
        for(int t=0;t<4;t++)n+=!!events[b][t];
        solo+=!n;one+=n==1;
    }
    if(id==1){
        assert(!events[3][1]&&events[13][0]>=2&&events[24][1]==1);
    }else if(id==2){
        assert(!events[11][0]&&!events[11][1]&&!events[12][0]&&!events[12][1]);
        assert(first[18]&&solo>=3&&one>=12);
        for(int b=5;b<=8;b++)assert(events[b][0]>=2);
    }else if(id==3){
        assert(events[3][2]==1&&one>=12&&solo>=2);
    }else if(id==7){
        assert(brushes+turns==6&&brushes);
    }else if(id==9){
        assert(solo>=3&&one>=10);
    }else if(id==11){
        for(int b=0;b<30;b++)
            assert(events[b][3]==(b==2||b==8||b==14||b==22||b==28));
    }else if(id==12){
        assert(!events[3][1]&&events[13][0]&&events[24][1]==1);
    }else if(id==13){
        assert(events[3][3]&&events[21][3]);
        assert(!events[17][3]&&!events[23][3]&&!events[28][3]);
    }else if(palette==2){
        int b=id==8?11:12;
        assert(sync&&apart>sync);
        assert(!events[b][1]&&!events[b][2]&&events[b][3]>=2);
        if(id==8)assert(!events[9][3]&&events[10][3]==1);
        if(id==10)assert(events[9][3]>=3&&events[9][2]==1);
    }
}
static void live_edits(void){
    for(int p=0;p<3;p++){
        begin(p==2?8:p==1?9:7,p,509);
        for(int j=0;j<350;j++){
            if(!(j%13))ls_button(L_ENV,1);
            if(!(j%23)){ls_button(L_EDIT,1);ls_button(L_EDIT,1);ls_turn(3+j%4,1);ls_button(L_GLO,1);}
            if(!(j%31))ls_turn(6,(j/31)%2?64:-64);
            advance();
            int lead=ls.v.lead;
            assert(lead<ls.v.now.parts);
            if(attack[lead]&&!ls.v.now.knob[3])
                assert(!control[lead][0]&&!control[lead][1]);
            for(int t=ls.v.now.parts;t<4;t++)assert(!key[t]);
        }
    }
    begin(8,2,33);
    ls_button(L_ENV,1);ls_button(L_ENV,1);
    int beats=0;
    for(int j=0;j<100;j++){
        advance();assert(!key[2]&&!key[3]);
        if(!(j%8))beats+=!!attack[1];
    }
    assert(beats>=6);
    for(int title=0;title<14;title++)for(int mode=0;mode<LS_PLAYBACK_COUNT;mode++){
        begin(title,0,91);ls.renderOnce=0;
        LS_Slot first,now;
        ls_pack(&first,&ls.v.now);
        for(int i=0;i<mode;i++){ls_button(L_SEQ,1);ls_button(L_SEQ,0);}
        assert(ls.v.playback==mode);
        ls_pack(&now,&ls.v.now);assert(!memcmp(&first,&now,sizeof now));
        for(int step=0;step<5000&&ls.passes<2;step++)advance();
        assert(ls.passes==2&&ls.v.play&&!ls.v.done&&!ls.v.bar&&!ls.v.step);
        assert(ls.v.now.id==(mode==LS_NEXT_TITLE?(title+2)%14:title));
        assert((ls.v.now.seed==91)==(mode==LS_REPEAT));
        if(mode==LS_REPEAT){ls_pack(&now,&ls.v.now);assert(!memcmp(&first,&now,sizeof now));}
    }
    begin(3,0,91);ls.renderOnce=0;ls_button(L_SEQ,1);
    uint32_t seed=ls.random;int changes=0;
    for(int j=0;j<3000&&changes<3;j++){
        advance();
        if(ls.random!=seed){seed=ls.random;changes++;assert(!ls.v.bar&&!ls.v.step);}
    }
    assert(changes==3&&ls.v.play);
}
static void readable_voices(void){
    for(int pal=0;pal<3;pal++){
        begin(0,pal,0);
        LS_Take current=ls.v.now,out;
        LS_Slot slot;
        for(int part=0;part<4;part++){
            const LS_Options *menu=ls_options(&current,part);
            ls_pack(&slot,&current);
            for(int n=0;n<menu->count;n++){
                slot.bytes[18+part]=menu->patch[n];
                assert(ls_read_slot(&out,&slot)&&out.patch[part]==menu->patch[n]);
            }
            for(int z=0;z<=255;z++){
                slot.bytes[18+part]=z;
                int expected=0;
                for(int n=0;n<menu->count;n++)if(menu->patch[n]==z)expected=1;
                assert(ls_read_slot(&out,&slot)==expected);
            }
        }
    }
}
// Check what is actually played, including the link into a wave after a seek.
// Sample the real REC sequence and verify contour, group and timing invariants.
static void readings(void){
    unsigned arcs=0,moods=0,spans=0;
    for(int id=0;id<14;id++)for(int palette=0;palette<3;palette++){
        unsigned seed=0x534f4e47u;
        int altered=0;
        for(int pass=0;pass<32;pass++){
            begin(id,palette,seed);
            int last=0,arc=-1,mood=-1,group=-1,role=-1,offset=0;
            int first[30]={0},land[30]={0};
            while(ls.v.play){
                advance();
                if(!ls.v.play)break;
                int b=ls.v.bar,l=ls.v.lead;
                if(!ls.v.step){
                    const LS_Note *line=ls_phrase_notes();
                    const LS_Note *base=ls_head+ls.line.index;
                    int n=ls.line.count;
                    if(!b){arc=ls_reading.arc;mood=ls_reading.mood;}
                    assert(arc==ls_reading.arc&&mood==ls_reading.mood);
                    arcs|=1u<<arc;moods|=1u<<mood;spans|=1u<<ls_reading.span;
                    if(group==ls_reading.group&&b<27)assert(role==ls_reading.role);
                    group=ls_reading.group;role=ls_reading.role;
                    if(b==3||b==24||((id==1||id==12)&&b==13))
                        assert(!memcmp(base,line,n*sizeof *line));
                    for(int j=0;j<n;j++){
                        assert(line[j].b>line[j].a&&line[j].b<=ls.v.length);
                        if(j)assert(line[j-1].b<=line[j].a);
                        altered+=line[j].a!=base[j].a;
                    }
                    if(palette==2){
                        offset+=ls.v.length-ls_lines[ls_source(b)*30+b].length;
                        if(b!=5&&b!=15&&b!=19&&b!=25)assert(!offset);
                    }
                }
                if(attack[l]){
                    if(!first[b]){
                        first[b]=key[l];
                        if((id==2&&ls_answer_line(b))||(id==7&&ls_wave_line(b)))
                            assert(last&&last%12==key[l]%12);
                    }
                    if(id==10&&ls_double_strike(b)&&ls.idx==2)assert(key[l]==first[b]);
                    last=land[b]=key[l];
                }
            }
            assert(first[3]%12==first[24]%12&&land[3]%12==land[24]%12);
            if(id==7||id==2){
                for(int b=1;b<30;b++)if(id==2?ls_answer_line(b):ls_wave_line(b)){
                    begin(id,palette,seed);
                    ls_locate(b);
                    do {advance();} while(!attack[ls.v.lead]&&ls.v.bar==b&&ls.v.play);
                    assert(ls.v.bar==b&&key[ls.v.lead]==first[b]);
                }
            }
            seed=ls_next();
        }
        assert(altered>0);
    }
    assert(arcs==15&&moods==31&&(spans&20)==20);
}

static void current_slots(void){
    for(int id=0;id<14;id++)for(int palette=0;palette<3;palette++){
        begin(id,palette,0);
        LS_Slot slot;
        LS_Take take;
        ls_pack(&slot,&ls.v.now);
        assert(slot.bytes[1]==2&&ls_read_slot(&take,&slot));
        slot.bytes[1]=1;
        assert(!ls_read_slot(&take,&slot));
    }
}

// Compare the melody as heard with the same attacks reached by a direct
// jump. No dependence on a previous title, a previous performance or REC.
typedef struct {
    uint8_t n,length,lead,op,key[18],time[18],velocity[18],release[18];
} Played;
static Played collect(void){
    Played p={.n=ls.line.count,.length=ls.line.length,.lead=ls.v.lead,.op=ls_reading.response};
    for(int j=0;j<p.n;j++){
        LS_Note e=ls_reading.notes[j];
        p.key[j]=ls_pitch(j);p.time[j]=e.a;p.velocity[j]=e.velocity;p.release[j]=e.b;
        assert(e.a<e.b&&e.b<=p.length);
        if(j)assert(e.a>=p.release[j-1]);
    }
    return p;
}
static void phrase_memory(void){
    int varied=0,recalls=0;
    unsigned ops=0;
    for(int id=0;id<14;id++){
        for(int i=0;i<5;i++){
            const LS_Rule *r=ls_rules[id]+i;
            assert(r->reply-r->call>=2&&r->reply-r->call<=6);
            assert(!ls_subject(id,r->reply)&&r->reply<29);
            assert(!i||r[-1].reply<r->call);
            assert(r->weight>0&&r->weight<100&&r->first!=r->second);
        }
        for(int prior=0;prior<id;prior++)
            assert(memcmp(ls_rules[prior],ls_rules[id],sizeof ls_rules[id]));
        for(int pal=0;pal<3;pal++){
            unsigned seed=0x534f4e47u;
            for(int trial=0;trial<24;trial++){
                Played music[30]={0};
                begin(id,pal,seed);
                if(trial==0)ls.v.now.knob[2]=0;
                if(trial==1)ls.v.now.knob[2]=100;
                if(trial==2)ls.v.now.knob[0]=0;
                if(trial==3)ls.v.now.knob[0]=35;
                if(trial==4)ls.v.now.knob[0]=100;
                LS_Take take=ls.v.now;
                int count=0,expected=0;
                while(ls.v.play){
                    advance();
                    if(!ls.v.play||ls.v.step)continue;
                    int b=ls.v.bar;
                    music[b]=collect();
                    if(music[b].op){
                        assert(expected==b&&ls_reading.pivot>0&&ls_reading.pivot+1<music[b].n);
                        assert(!ls.memory.reply);
                        assert(!ls_subject(id,b)&&b!=29);
                        ops|=1u<<(music[b].op-1);
                        count++;
                    }
                    expected=ls.memory.reply;
                }
                assert(!expected&&count<=5&&(!trial?!count:count>0));
                for(int b=0;b<30;b++)if(music[b].op){
                    begin(id,pal,seed);ls.v.now=take;ls_locate(b);
                    assert(!ls.memory.reply);
                    ls_start_line();Played jump=collect();
                    assert(!memcmp(&music[b],&jump,sizeof jump));
                    assert(ls.random==seed&&!ls.memory.reply);
                    ls_prepare_line();Played raw=collect();
                    assert(raw.n==jump.n&&raw.length==jump.length&&raw.lead==jump.lead);
                    for(int j=0;j<raw.n;j++){
                        if(!j||j+1==raw.n){
                            assert(raw.time[j]==jump.time[j]&&raw.key[j]==jump.key[j]);
                        }
                        if(pal==2&&raw.time[j]%4==0)assert(raw.time[j]==jump.time[j]);
                    }
                    recalls++;
                    varied+=memcmp(raw.key,jump.key,18)||memcmp(raw.time,jump.time,18);
                }
                seed=seed*1664525u+1013904223u;
            }
        }
    }
    assert(ops==255&&varied>recalls/2);
    printf("Phrase memory: %d reproducible replies, %d with altered pitch or timing\n",recalls,varied);
}

int main(void){
    phrase_memory();
    readings();current_slots();
    readable_voices();
    for(int id=0;id<14;id++)for(int p=0;p<3;p++)for(unsigned i=0;i<8;i++){
        uint32_t seed=0x534f4e47u+i*8831u;
        uint32_t first=check(id,p,seed,-1);
        assert(first==check(id,p,seed,-1));
        check(id,p,seed,0);
        check(id,p,seed,100);
        if((!p&&(id==1||id==2||id==3||id==7||id==12))||(p==1&&(id==9||id==11))||(p==2&&(id==8||id==10||id==13)))
            roles(id,p,seed);
    }
    pedal_controls();live_edits();
    puts("Arrangement OK: 336 takes, repeats, phrase roles, control extremes, drone releases, live edits, three roam transitions");
}
