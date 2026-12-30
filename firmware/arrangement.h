// SPDX-License-Identifier: AGPL-3.0-only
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
        if(!antiphon&&!surge&&pair+1<end&&b!=29&&!(c->id==1&&b==13)){
            // Alternating which half supplies the chair avoids skipping the
            // winds when the underlying score alternates on every line.
            int source=pair+(((pair-start)/2)&1);
            lead=ls_lines[(score*3+bank)*30+source].lead;
        }
    }
    if(lead>=c->parts||(c->palette==1&&lead==1))return 0;
    return lead;
}

// The partner listens for a held note or the end of a group. During runs
// it sustains one outline tone instead of filling every intervening step.
static void ls_partners(int energy,int density){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int longform=c->palette==1;
    int i=v->step,left=v->length-i;
    if(!ls.idx||i<2||left<2||c->parts<=1+longform)return;
    int players[3],n=0;
    for(int t=0;t<c->parts;t++)
        if(t!=v->lead&&!(longform&&t==1))players[n++]=t;
    if(!n)return;
    const LS_Note *line=ls_head+ls.line.index;
    int age=i-line[ls.idx-1].a;
    int room=ls.idx<ls.line.count?line[ls.idx].a-i:left;
    int since=i-ls.lastAnswer;
    // Brief interlocking is reserved for the crest, never for a whole take.
    int flourish=!longform&&v->chapter==3&&density>56&&ls_roll(0,72)<c->knob[2];
    int space=longform?6:c->parts==2?5:4;
    if(flourish)space=3;
    if(density>85)space--;
    if(since<space)return;
    int echo=age>=1&&room>=2&&(age==2||age+room==3);
    int anchor=age==0&&i>=3&&since>=space+1&&room<=3;
    int weave=flourish&&age==1&&room==1;
    int close=age>=4&&room==3;
    if(!echo&&!anchor&&!close&&!weave)return;
    int chance=density+(echo?28:14)+(since>=8?16:0);
    if(anchor&&!flourish&&(since<7||c->parts==2))chance-=20;
    if(density<30)chance=chance*density/30;
    if(ls_roll(i,73)>=chance)return;
    int seat=ls_roll(0,74)%n;
    if(n>1&&ls.answers&&(!anchor||ls.answers>1))seat=(seat+ls.answers)%n;
    int t=players[seat],z=c->patch[t];
    int settle=ls.idx==ls.line.count||close;
    int pitch=ls.last;
    if(!settle&&ls_roll(i,75)<53)pitch=ls_move(pitch,-2);
    // Put a shared pitch in a separate register where the patch permits it.
    if(pitch==ls.last){
        if(pitch-12>=ls_range[z][0])pitch-=12;
        else if(pitch+12<=ls_range[z][1]&&pitch<ls_range[z][0])pitch+=12;
    }
    int span=anchor?6:ls_bound(room+1,3,6);
    if(z==12||weave)span=2;
    else if(t==3)span=ls_bound(span,2,4);
    int vel=43+energy/5+(echo?3:0)-(settle?5:0);
    ls_sound(t,ls_fit(pitch,z),vel,ls_bound(span,1,left),0);
    ls.lastAnswer=i;ls.answers++;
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
    if(!c->knob[1]||c->parts<2||(c->muted&2)||v->thin||b==29||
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
        int attack=ls.idx&&ls_head[ls.line.index+ls.idx-1].a==v->step;
        if(++ls.pedalAge>=limit&&(attack||ls.pedalAge>=limit+6)){
            ls_quiet(1);return;
        }
    }
    if(!(ls.grid%2)){
        int depth=c->knob[3],wave=ls_swell(74);
        if(z==53){
            // Let the throat carry the low register. A few partials
            // emerge gradually without a second movement in the bass.
            ls_gesture(1,0,68+(energy-44)*depth/180);
            ls_gesture(1,1,10+(wave+energy/5)*depth/56);
            ls_gesture(1,2,41+ls_swell(106)*depth/50);
            ls_gesture(1,3,depth*5/6);
        }else if(z==41||z==35||z==22){
            // The reed models can shade in a fifth above the root.
            ls_gesture(1,3,(wave+energy/5)*depth/(z==41?36:65));
            ls_gesture(1,1,(2+ls_swell(106))*depth/125);
        }else if(z==20)ls_gesture(1,1,(2+wave)*depth/100);
    }
}

// Leave the foot on the primary beat. A response belongs to a group of
// cycles, not to a random tick. Let a drum break silence the offbeat too.
static void ls_pulse(int energy,int density){
    LS_View *v=&ls.v;
    const LS_Take *c=&v->now;
    int b=v->bar,theme=c->knob[0],blade=c->id==10&&theme,wine=c->id==8&&theme;
    if((blade&&(!b||b==17||b==23||b>=28))||(wine&&(b==13||b==21)))return;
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
    int hit=0;
    if(!wine||(b>=2&&b!=22&&b<26)){
        if(!tick)hit=phase?99:111;
        else if(tick==second)hit=phase==2?89:78;
        else if(tick==third)hit=blade?99:82;
        else if(tick==lift||tick==roll)hit=tick==roll?51:65;
        if(hit){
            int soft=hit<70;
            int rim=soft?106:tick?48:0;
            ls_gesture(3,1,ls_bound(rim*c->knob[3]/75,0,127));
            int accent=(int)((pattern>>(phase*3))&7)-3;
            ls_sound(3,soft?48:tick?43:40,hit+accent+(energy-64)/6,soft?1:2,0);
        }
    }
    if(b<28){
        if(!tick)ls_sound(2,ls_scale(-5),56,blade?7:5,0);
        else if(tick==(blade?8:6)&&phase!=1&&!space&&density>28)
            ls_sound(2,ls_scale(-2),49,2,0);
    }
    if(hit||space||!(tick%2)||density<20)return;
    // The jaw harp / pluck has a repeated answer of its own. Clear it
    // before the fill, leaving the last accent audible in the full mix.
    int reply=blade?5:wine?5:3;
    if(answer&&tick>=reply)return;
    if(tick!=reply&&(phase==1||ls_roll(v->step,16)>=density-22))return;
    int k=ls_fit(ls_move(ls.last,-2),c->patch[1]);
    ls_sound(1,k,(blade?65:50)+(tick==reply?7:0),1+(tick%3==0),0);
}
