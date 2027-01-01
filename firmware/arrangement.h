// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Accompaniment on the existing sixteenth-note clock. All decisions are
// bounded and use the take's seed, never the random state used by REC.
static int ls_chair(int score,int bank,int lead){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int b=v->bar;
    if(c->palette==2)return 0;
    if(c->palette==0){
        // Let one player complete the question before passing the line.
        // Keep the three statements of Plum Blossom and the final cadence.
        int start=ls_cut[v->chapter],end=ls_cut[v->chapter+1];
        int pair=b-((b-start)&1);
        int antiphon=c->id==2&&c->knob[0]&&v->chapter==2;
        int surge=v->chapter==3&&ls_roll(0,71)<c->knob[2];
        int verse=score==12&&((b>=3&&b<=5)||(b>=13&&b<=15)||(b>=24&&b<=26));
        if(score!=14&&!antiphon&&!surge&&!verse&&pair+1<end&&b!=29&&!(c->id==1&&b==13)){
            // Alternating which half supplies the chair avoids skipping the
            // winds when the underlying score alternates on every line.
            int source=pair+(((pair-start)/2)&1);
            lead=ls_lines[(score*3+bank)*30+source].lead;
        }
    }
    if(c->palette==0&&score==2&&c->knob[0]&&b>=11){
        if(ls_answer_line(b))lead=1;
        else if(ls_answer_line(b+1))lead=0;
    }
    if(lead>=c->parts||(c->palette==1&&lead==1))return 0;
    return lead;
}

// Pick an action before playing the line. Prefer a high, sustained note or
// the end of an arc. A fast passage can get one three-stroke dynamic gesture
// instead. Both decisions are reproducible when looping or seeking.
static void ls_articulation(void){
    const LS_Note *line=ls_phrase_notes();
    int n=ls.line.count,best=-1,run=-1,weight=-1;
    ls.turn=255;ls.brush=0;
    for(int j=0;j<n;j++){
        int duration=line[j].b-line[j].a;
        int peak=j&&j+1<n&&line[j-1].key<line[j].key&&line[j].key>=line[j+1].key;
        int score=ls_roll(line[j].a,3)+peak*40+(j==n-1?24:0);
        if(duration>=2){
            const LS_PlayerStyle *p=&ls_player_styles[ls.v.now.patch[ls.v.lead]];
            // Give a late breath or slow left hand time to develop.
            score+=ls_bound(duration,2,5)*(8+p->delay/5);
            if(duration==2&&p->delay>=30)score-=22;
            if(score>best){best=score;ls.turn=j;}
        }else if(j+2<n&&line[j+2].a-line[j].a<=3&&score>weight){
            weight=score;run=j;
        }
    }
    if(run>=0&&(best<0||n*3>ls.line.length*2)){
        ls.turn=run;ls.brush=1;
    }
}

enum { LS_ALONE, LS_ENDING, LS_BOW, LS_WALK, LS_JOIN };
static int ls_string(int z){return z==0||z==4||z==5||z==6||z==11||z==12;}
static int ls_preview(void){
    const LS_Take *c=&ls.v.now;
    if(c->knob[2]){
        if(ls_reading.arc==LS_TWO_WAVES)return 1;
        if(ls_reading.arc==LS_SUSPENDED)return 0;
    }
    return (int)(ls_hash(c->seed+c->id*37u)%100u)<c->knob[2];
}

// Plan in pairs of phrases. The choice of chair and the spacing of a
// walking part stay related even when the lengths of the two lines differ.
static void ls_plan(void){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int b=v->bar,start=ls_cut[v->chapter],pair=b-((b-start)&1);
    int air=c->palette==1,id=c->knob[0]?c->id:0;
    int group=ls_reading.group;
    unsigned draw=ls_hash(c->seed+group*127u+c->id*373u);
    int seats[3],n=0;
    ls.style=LS_ALONE;ls.partner=ls.extra=255;
    if(c->palette==2||!b||b==29)return;
    for(int t=0;t<c->parts;t++){
        if(air&&id==11&&t==3&&c->patch[t]==12)continue;
        if(t!=v->lead&&!(air&&t==1))seats[n++]=t;
    }
    if(!n)return;
    int t=seats[draw%n],role=LS_BOW;
    int change=(int)((draw>>8)%100u)<c->knob[2];
    int crest=b>=18&&b<=22;
    if(b<3||b>=27||b==23||b==8)role=LS_ENDING;
    else if((b==17&&ls_preview())||
            (b==pair&&change&&((draw>>16)%3==0)&&!crest))role=LS_ALONE;
    else if(air){
        if(b==3||b==24||b==14||b==21)role=LS_ALONE;
        else if(!v->lead)role=change||crest?LS_BOW:LS_ENDING;
        else {t=0;role=LS_WALK;}
    }else if(b==18||(b==16&&ls_preview()))role=LS_JOIN;
    else if(v->lead&&(change||crest||b==5||b==6)){t=0;role=LS_WALK;}
    else if(b==3||(!change&&b!=pair&&!crest))role=LS_ENDING;
    // A group can keep the same accompanist, thin to a late response
    // or sustain a walking figure. Preserve each title's named entrances.
    if(b>=4&&b<27&&b!=8&&b!=17&&b!=18&&b!=23&&b!=24&&
       role!=LS_JOIN&&!(air&&(b==14||b==21))){
        switch(ls_reading.role){
        case LS_WEAVE: if(v->lead){t=0;role=LS_WALK;}else role=LS_BOW;break;
        case LS_EASE: role=LS_ENDING;break;
        case LS_BARE:
            if(!air&&c->id!=2&&c->id!=3&&b-ls_reading.group<2)role=LS_ALONE;
            else if(role!=LS_ALONE)role=LS_ENDING;
            break;
        case LS_BEAT: if(role!=LS_ALONE)role=ls_string(c->patch[t])?LS_WALK:LS_BOW;break;
        }
    }
    if(!air){
        // The same statement is framed three ways: exposed, carried from
        // below, then answered after its final attack.
        if(id==1){
            if(b==3)role=LS_ALONE;
            if(b==13){role=LS_WALK;t=0;}
            if(b==24)role=LS_ENDING;
        }else if(id==12){
            // A solo toast, the flute in the middle verse and one late reply.
            if(b==3||b==17||b==23||b>=27)role=LS_ALONE;
            if(b==13){t=0;role=LS_WALK;}
            if(b==24){t=1;role=LS_ENDING;}
        }else if(id==2){
            if(b==3||b==11||b==12)role=LS_ALONE;
            if(b==4||b==13)role=LS_ENDING;
            if(b>=5&&b<=8&&v->lead){t=0;role=LS_WALK;}
        }else if(id==3){
            if((b==3||b==4||b==24)&&n>1){t=2;role=b==4?LS_BOW:LS_ENDING;}
            if(b==7||b==13)role=LS_ALONE;
        }else if(id==4||id==5){
            if(b==3||b==11||b==23)role=LS_ALONE;
            if(b==24)role=LS_ENDING;
        }else if(id==14){
            // Let the pipa or xiao finish the landing. The zheng moves
            // underneath, with the dulcimer reserved for glints of light.
            if(b==3||b==9||b==23||b==28)role=LS_ALONE;
            else if(ls_sunset_landing(b)||b==24){
                t=v->lead?0:1;role=LS_ENDING;
            }else if(n>=2&&v->lead!=2){
                t=2;role=b>=15&&b<=22?LS_WALK:LS_BOW;
            }else {t=v->lead?0:1;role=v->lead?LS_WALK:LS_BOW;}
        }else if(id==7){
            if(b>=9&&b<=12&&v->lead){t=0;role=LS_WALK;}
            if(b==13||b==21)role=LS_ALONE;
            if(crest&&b!=21&&n==3){t=3;role=LS_WALK;}
        }
    }
    if(t==v->lead||t>=c->parts)return;
    if(!air&&id==14){
        ls.style=role;ls.partner=t;
        if(n==3&&role!=LS_ALONE&&(b==6||b==12||b==18||b==21||b==25))ls.extra=3;
        return;
    }
    if(role==LS_WALK&&!ls_string(c->patch[t]))role=LS_BOW;
    ls.style=role;ls.partner=t;
    if(ls_reading.role==LS_EASE&&role!=LS_JOIN&&b!=12)return;
    if(n>1&&!air&&role!=LS_ALONE&&
       (role==LS_JOIN||(crest&&(change||id==7))||(id==7&&b==12))){
        for(int j=0;j<n;j++)if(seats[j]!=t){ls.extra=seats[j];break;}
    }
}

static void ls_partners(int energy,int density){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int i=v->step,left=v->length-i,t=ls.partner,style=ls.style;
    // Sound the bell only at the ends of the prelude, three cycles and coda.
    int b=v->bar;
    if(c->id==11&&c->knob[0]&&c->palette==1&&c->patch[3]==12&&
       (b==2||b==8||b==14||b==22||b==28)&&i==ls_phrase_notes()[ls.line.count-1].a)
        ls_sound(3,b==22?60:53,58,left,0);
    if(style==LS_ALONE||t>=c->parts||t==v->lead||!ls.idx)return;
    int fixed=density>=12&&((c->id==2&&b>=5&&b<=8)||(c->id==3&&b==3)||b==13||b==24);
    if(density<26&&!fixed&&ls_roll(0,73)>=density*100/26)return;
    const LS_Note *line=ls_phrase_notes();
    int end=line[ls.line.count-1].a,z=c->patch[t],air=c->palette==1;
    int late=end+(v->length-end>=5?2:v->length-end>=3?1:0);
    int first=line[0].a,vel=46+energy/6,span=0,k=ls.last;
    // A second colour briefly joins the crest, never the next phrase.
    vel+=ls_reading.shade/2;
    int other=ls.extra;
    if(other<c->parts&&other!=v->lead&&density>=42&&
       (i==(style==LS_JOIN||v->chapter==3?first:end)||
        (density>75&&i==end&&end-first>=8))){
        int patch=c->patch[other];
        ls_sound(other,ls_fit(ls.last-12,patch),vel-4,ls_bound(left,1,8),0);
    }
    // One delayed entrance brings all four chairs together for a moment.
    // Recheck live settings so a removed player cannot steal the lead.
    if(c->parts==4&&other<4&&density>=52&&i==first+3&&
       (style==LS_JOIN||v->bar==18)){
        for(int j=0;j<4;j++)if(j!=v->lead&&j!=other&&j!=t)
            ls_sound(j,ls_fit(ls_move(k,-2),c->patch[j]),vel-8,ls_bound(left,1,4),0);
    }
    if(style==LS_ENDING){
        if(i!=late)return;
        span=left;vel-=3;
    }else if(style==LS_WALK){
        // A short, recurring low/high figure, shaped in groups of four.
        int plum=c->id==1&&c->knob[0]&&v->bar==13;
        int rapid=c->id==7&&v->chapter==3&&c->knob[0];
        int stride=air||density<31?8:4;
        int offset=plum?0:rapid?3:air?2:1;
        int u=i-first-offset;
        if(u<0||left<2)return;
        if(plum){if(u&&u!=8&&u!=12)return;}
        else if(rapid){if(u%8!=0&&u%8!=3)return;}
        else if(u%stride&&!(density>84&&u%8==6&&left>=3))return;
        int high=plum?u==8:((u/stride)&1);
        while(k>59)k-=12;
        if(high||air||rapid)k+=12;
        if(u&&u%8==4&&ls_roll(0,75)<c->knob[2])k=ls_move(k,-1);
        span=rapid?2:stride;
        vel+=(u%8?1:11)-(air?6:0);
    }else{
        int join=style==LS_JOIN;
        int onset=join?first:first+(air?4:2)+ls_roll(0,74)%3;
        int second=end-onset>=7&&density>32;
        if(i==onset)span=second?ls_bound(end-i-1,3,9):ls_bound(left,3,10);
        else if(i==end&&second){span=left;vel-=4;}
        else if(density>79&&i==onset+6&&end-i>=4)span=3;
        else span=0;
        if(!join&&i!=end&&ls_roll(0,75)<c->knob[2])k=ls_move(k,-2);
    }
    if(style!=LS_WALK&&k-12>=ls_range[z][0])k-=12;
    if(span)ls_sound(t,ls_fit(k,z),vel,ls_bound(span,1,left),0);
}

// A slow colour trajectory above a fixed tonic. The cycle is measured in
// steps, independent of the phrase counter; the integer triangle has no LUT.
static int ls_swell(unsigned period){
    unsigned u=ls.grid%period;
    return (int)((u>period/2?period-u:u)*32/period);
}
static void ls_pedal(int energy){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int z=c->patch[1],b=v->bar,root=ls_scale(-5);
    if(!c->knob[1]||c->parts<2||(c->muted&2)||b==29||
       (c->id==9&&c->knob[0]&&b==28)){
        ls_quiet(1);return;
    }
    // A plucked bass cannot hold air. Renew its root while the string decays.
    if(z==33){
        if(!ls.sounding[1]){
            int turn=ls.grid%24>=18&&v->chapter>=2&&v->chapter<4;
            ls_sound(1,root+(turn?7:0),turn?65:81,6,0);
        }
        return;
    }
    int air=z==20||z==39;
    if(!ls.sounding[1]){
        ls.pedalAge=0;
        int vel=63+c->knob[1]/4-(z==20||z==53?6:0);
        ls_sound(1,root,vel,2,0);
    }
    if(!ls.sounding[1])return;
    // Keep the gate open across line boundaries. Breathe under a melody
    // attack, with an upper limit for very long held notes and empty lines.
    ls.off[1]=2;
    if(air){
        int limit=c->bpm*(z==20?6:9)/15;
        int attack=ls.idx&&ls_phrase_notes()[ls.idx-1].a==v->step;
        if(++ls.pedalAge>=limit&&(attack||ls.pedalAge>=limit+6)){
            ls_quiet(1);return;
        }
    }
    if(!(ls.grid%2)){
        int depth=c->knob[3],wave=ls_swell(144+2*(c->seed%19u));
        const LS_PlayerStyle *p=&ls_player_styles[z];
        // The drone keeps its own time across phrases. Follow each
        // player's contour over a long breath, within one fader step.
        int u=(ls.grid%(128u+p->peak))*128/(128+p->peak);
        int gain=ls_gain_curve(p,u);
        int level=c->level[1];
        ls_volume(1,level?ls_bound(level+ls_bound(gain/2,-1,1),1,127):0);
        if(z==53){
            // Let the throat carry the low register. A few partials
            // emerge gradually without a second movement in the bass.
            ls_gesture(1,0,68+(energy-44)*depth/180);
            ls_gesture(1,1,10+(wave+energy/5)*depth/56);
            ls_gesture(1,2,41+ls_swell(106)*depth/50);
            ls_gesture(1,3,depth*5/6);
        }else if(z==41||z==35||z==22){
            // The reed models can shade in a fifth above the root.
            ls_gesture(1,3,(3+2*wave+energy/8)*depth*p->amount/1536);
            ls_gesture(1,1,(2+ls_swell(106))*depth/125);
        }else if(z==20||z==39)ls_gesture(1,1,(2+wave)*depth*p->amount/2200);
    }
}

static void ls_drum(int hit,int rim,int left){
    ls_sound(3,hit<70?48:rim?43:40,hit,hit<70||left==1?1:2,rim);
}

// Keep the underlying metre running even when one player drops out.
// A cadence can suspend the cycle for one short, phrase-relative response.
// Read the actual attacks after phrase timing and recall. A stroke can
// shadow the qin, answer during its sustain or wait until the next group.
// Nothing runs on a repeating drum clock, even at full density.
static void ls_rite(int energy,int density,int root,int drums){
    LS_View *v=&ls.v;
    const LS_Note *notes=ls_phrase_notes();
    int b=v->bar,i=v->step,left=v->length-i,n=ls.line.count;
    if(n<3||!b||b==17||b==23||b>=28)return;
    int summit=b>=18&&b<=22;
    int call=notes[2].a;
    int late=notes[n-1].a;
    int group=ls_roll(0,132),answer=ls_roll(0,133);
    int delay=group<34?0:group<77?1:2;
    int silent=b<3||b==6||b==13||b==24||b==27||
        (!summit&&b!=3&&ls_reading.role==LS_BARE&&b==ls_reading.group);
    int first=b==3||b==18?0:call+delay;
    int last=late+(answer<42?0:answer<72?1:2);
    int middle=notes[n/2].a+(answer%2);
    int hit=0,rim=0;
    if(drums&&!silent){
        if(i==first)hit=82+energy/6;
        else if(i==last&&last>first+3&&density>=23&&(summit||answer<66)){
            hit=69+energy/8;rim=52;
        }else if(summit&&density>=36&&i==middle&&i>first+2&&i<last-2){
            hit=75;rim=32;
        }else if((b==10||b==16||b==20||b==22)&&density>=30&&left==2){
            hit=56;rim=91;
        }
        if(hit)ls_drum(hit,rim,left);
    }
    // Low reeds support a whole gesture. The ruan answers in the open
    // space between attacks, and can mark the pulse on its own in a duo.
    int breath=b==2||b==5||b==8||b==12||b==16||summit||b==25;
    if(breath&&i==(summit?0:call)&&density>=16)
        ls_sound(2,root,53+energy/9,ls_bound(left-2,3,18),0);
    if(hit||left<2||b==3||b==24||!ls.idx)return;
    int stroke=ls.idx-1;
    const LS_Note *q=notes+stroke;
    if(i==q->a)return;
    int next=stroke+1<n?q[1].a:v->length;
    int reply=stroke==(group<50?0:1)||stroke==n-1||
        (stroke==n/2&&density>=31)||(!drums&&stroke==2);
    if(reply&&next-q->a>=2&&i==q->a+(next-q->a)/2){
        int k=ls_fit(stroke==n-1?root+12:ls_move(ls.last,-2),v->now.patch[1]);
        ls_sound(1,k,54+energy/8,ls_bound(next-i,1,4),0);
    }
}
static void ls_pulse(int energy,int density){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int b=v->bar,theme=c->knob[0],blade=c->id==10&&theme,wine=c->id==8&&theme;
    int i=v->step,left=v->length-i,root=ls_scale(-5);
    int drums=c->parts==4&&!(c->muted&8);
    if(c->parts==1||(blade&&(!b||b==13||b==17||b==23||b>=28))||
       (wine&&(b==9||b==13||b==17||b==21)))return;
    // A two- or four-phrase drum role. The clock continues during a
    // withdrawal. The plucked pair and bass can still carry the metre.
    int group=ls_reading.role;
    int soloTurn=(wine&&b==11)||(blade&&b==12);
    int exposed=drums&&!soloTurn&&b>3&&b<27&&b!=18&&b!=21&&
        group==LS_BARE&&b-ls_reading.group<2;
    if(c->id==15&&theme){
        ls_rite(energy,density,root,drums);return;
    }
    if(c->id==13&&theme){
        // Alternating half-bars. The block yields its downbeat to the
        // pluck, then anticipates the next. Give the cadence to the pipa.
        if(!b||b==17||b==23||b>=28)return;
        int beat=i%8,answer=(i/8+b)&1;
        int pickup=answer&&density>=35&&ls_roll(i-beat,82)<c->knob[2]+15;
        if(drums&&!exposed&&b>=3){
            if(!beat&&!pickup)ls_drum(88+energy/10,0,left);
            if(beat==4&&!answer&&density>=24)ls_drum(76,54,left);
            if(beat==7&&pickup)ls_drum(63,86,left);
        }
        if(!beat&&!answer&&b>=2)ls_sound(2,root,55,ls_bound(left,1,6),0);
        int busy=ls.idx&&ls_phrase_notes()[ls.idx-1].a==i;
        if(!busy&&(beat==2||(beat==6&&answer&&density>=28))){
            int k=ls_fit(beat==2?root+7:ls_move(ls.last,-2),c->patch[1]);
            ls_sound(1,k,61+energy/10,ls_bound(left,1,2),0);
        }
        return;
    }
    if(drums&&((wine&&(b==10||b==14))||(blade&&(b==9||b==14)))){
        int gap=blade?ls_bound(v->length/4,4,7):2;
        if(!i)ls_sound(2,root,blade?62:51,v->length-gap,0);
        if(blade){
            if(left==gap)ls_drum(85,56,left);
            else if(left==2||(left==3&&density>40))ls_drum(63,92,left);
            else if(left==1)ls_drum(111,0,left);
        }else if(left==2)ls_drum(82,48,left);
        else if(i%8==5&&left>3&&density>=27)
            ls_sound(1,ls_fit(ls_move(ls.last,-2),c->patch[1]),55,2,0);
        return;
    }
    unsigned period=blade?14u:8u,cycle=ls.grid/period;
    int tick=ls.grid%period,phase=cycle%4;
    unsigned pattern=ls_hash(c->seed+991u*(cycle/4)+c->id*31u);
    int strength=c->knob[2],body=b>=3&&b<24;
    int change=strength&&((pattern>>8)%100u<(unsigned)(strength+24));
    int ending=b==8||b==17||b==23||b==27;
    int tail=v->step+(int)period/2>=v->length;
    if(ending&&tail&&tick&&strength)return;

    // In each response change one weight, displace it, or let it fall away.
    // The wine lilt (3+3+2) and the long final stroke (4+4+6) keep their feet.
    // Five shapes ride on the four-cycle accents. A pickup, a hole and
    // a shifted stroke reappear at different places in successive lines.
    int shape=(ls_hash(c->seed+c->id*31u)%5u+2*(cycle/4))%5u;
    int answer=phase==3&&change;
    int turn=phase==2&&change&&body&&density>=37;
    int space=(phase==1&&(density<40||(change&&shape==3)))||
              (answer&&(!body||shape==0))||(turn&&shape==1);
    int second=wine?3:4,third=blade?8:wine?6:-1;
    int lift=-1,roll=-1;
    if(space){
        if(third<0||(change&&shape==3))second=-1;
        else third=-1;
    }else if(answer&&body&&density>=32){
        if(wine){
            if(shape==1||shape==4)lift=5;
            else if(shape==3)third=-1;
            else second=-1;
        }else if(blade){
            if(shape==1||shape==2){
                lift=12;
                if(density>72&&shape==2)roll=13;
                else second=-1;
            }else if(shape==4)third=-1;
        }else{
            if(shape==1)lift=7;
            else if(shape==2)second=5;
            else if(shape==3)second=3;
            else second=-1;
        }
    }else if(turn){
        if(wine){if(shape==3||shape==4)second=-1;}
        else if(blade){if(shape==2||shape==3)third=-1;}
        else second=shape==0?6:shape==2?3:4;
    }
    if(density<23&&phase!=0)second=third=-1;
    // The drum takes one complete turn with the lead. On other turns
    // the bass anticipates or follows it. Reserve unison for an arrival.
    int feature=drums&&((wine&&b==11)||(blade&&b==12)||(body&&answer&&shape==2));
    int arrival=(b==18||(b==16&&ls_preview()))&&i<(int)period;
    int together=arrival||(body&&!phase&&(!change||shape!=1));
    if(group==LS_BEAT&&drums&&body&&!arrival&&b!=21&&phase==2)feature=1;
    int strings=wine&&(b<2||b==22||b>=26);
    int withdraw=change&&phase==1&&body&&shape==4&&!together&&!feature;
    if(exposed&&!soloTurn){withdraw=1;feature=0;}
    if(soloTurn)withdraw=0;
    if(group==LS_EASE&&!soloTurn&&!arrival){
        // Leave only the strong stroke or its echo, never fill the gap.
        if(phase&1)second=-1;else third=-1;
        lift=roll=-1;
    }
    int hit=0;
    if(drums&&!strings&&!withdraw){
        if(!tick)hit=phase?99:111;
        else if(tick==second)hit=phase==2?89:78;
        else if(tick==third)hit=blade?99:82;
        else if(tick==lift||tick==roll)hit=tick==roll?51:65;
        if(hit){
            int accent=(int)((pattern>>(phase*3))&7)-3;
            accent+=ls_reading.shade/2;
            ls_drum(hit+accent+(energy-64)/6,hit<70?106:tick?48:0,left);
        }
    }
    if(feature)return;
    int bass=c->parts>=3&&!(c->muted&4);
    int at=(!drums||strings||withdraw||together)?0:blade?6:wine?2:3;
    if(bass&&b<28&&tick==at&&left>=2){
        int span=blade?16:wine?10:9;
        if(arrival||!ls.sounding[2])
            ls_sound(2,root,together?63:55,ls_bound(span,1,left),0);
    }
    if(density<20||left<2)return;
    // When only two parts are enabled, the second chair can carry the
    // metre on its own. Never ask a missing drum to mask an audible note.
    int reply=blade?5:wine?5:3;
    int foot=!drums&&!bass&&!tick;
    if(!foot){
        if(hit||space||!(tick%2)||(answer&&tick>=reply))return;
        if(tick!=reply&&(phase==1||ls_roll(i,16)>=ls_bound(density-22,0,46)))return;
    }
    int k=ls_fit(foot?ls_scale(0):ls_move(ls.last,-2),c->patch[1]);
    ls_sound(1,k,(blade?65:50)+(foot?13:tick==reply?7:0),1+(tick%3==0),0);
}
