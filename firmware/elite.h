// SPDX-License-Identifier: AGPL-3.0-only
// Elite-only controls. Process snapshots in the audio thread, never on LCD refresh.
static void ls_elite_key(int k,int down,int velocity){
    LS_View *v=&ls.v;
    if(down&&v->reset){ls_reset_cancel();return;}
    if(down&&v->page==L_BOOK)return;
    if(down){ls_wake();ls_opening_skip();}
    ls_play_key(k,down,48+k+12*v->oct,velocity);
}
static void ls_elite_control(int pad){
    // Top: sections and textures. Bottom: ensemble, reply, ambience, strum.
    if(pad<5)ls_pad(ls_black[pad],1);
    else if(pad<8){
        int delta=pad-5-ls.v.now.palette;
        if(delta)ls_turn(1,delta);
    }else if(pad<13)ls_pad(ls_black[pad-3],1);
    else if(pad==15)ls_pad(ls_black[10],1);
    else{
        int b=pad==13?L_SCL:L_LFO;
        ls_button(b,1);
        ls_button(b,0);
    }
}

// A fader only takes over after crossing its target. Remember the actual
// position within a seven-step FX detent until an external edit changes it.
typedef struct {
    uint8_t ready,previous[4],caught[4],written[4],id,palette;
    uint32_t seed;
} LS_Faders;
static LS_Faders ls_faders;
static void ls_elite_switch(int button){
    LS_View *v=&ls.v;
    if(v->reset){ls_reset_cancel();return;}
    if(v->page==L_BOOK)return;
    ls_wake();ls_opening_skip();
    if(button==SMK_BTN_KNOB_BANK){
        v->page=v->page==L_PATCH?L_NORMAL:L_PATCH;
        v->toast=0;
    }else if(button==SMK_BTN_FADER_BANK){
        v->levels^=1;
        ls_faders.ready=0;
        ls_tip(L_BANK,v->levels);
    }else{
        v->drums=button==SMK_BTN_RIGHT;
        ls_tip(L_PADS,v->drums);
    }
}
static int ls_elite_faders(const volatile uint8_t *values,int enabled){
    LS_View *v=&ls.v;
    LS_Take *c=&v->now;
    LS_Faders *f=&ls_faders;
    if(!enabled||v->reset||v->opening||v->page==L_BOOK||v->page==L_SHARE||v->page==L_HELP){
        f->ready=0;
        return 0;
    }
    if(!f->ready||f->seed!=c->seed||f->id!=c->id||f->palette!=c->palette){
        f->ready=1; f->seed=c->seed; f->id=c->id; f->palette=c->palette;
        for(int i=0;i<4;i++){f->previous[i]=values[i];f->caught[i]=0;}
        return 0;
    }
    int moved=0;
    for(int i=0;i<4;i++){
        int old=f->previous[i],x=values[i];
        int current=v->levels?c->level[i]:c->fx[i];
        if(f->written[i]!=current)f->caught[i]=0;
        if(x==old||((x==old+1||x==old-1)&&x!=0&&x!=127))continue;
        moved=1; f->previous[i]=x;
        ls_wake();
        int target=v->levels?current:(ls_fx_position(c,i)*127+50)/100;
        if((old-target)*(x-target)<=0)f->caught[i]=1;
        if(f->caught[i]){
            if(v->levels){
                c->level[i]=x;
                ls_volume(i,x);
            }else ls_fx_set(c,i,1+(x*(LS_FX_STEPS-1)+63)/127);
            f->written[i]=v->levels?c->level[i]:c->fx[i];
        }
        v->faderPickup=!f->caught[i];
        v->faderTarget=v->faderPickup?target:x;
        ls_tip(L_FADER,i);
    }
    return moved;
}

// Two independent one-shots use the existing SiZhu kit. Never replace a
// player, consume a take's RNG, or route a release to the current melody.
typedef struct {
    sizhu_state state;
    sz_note note;
    uint32_t left;
} LS_Drum;
static LS_Drum ls_drums[2];
static uint16_t ls_last_hits,ls_rolls,ls_accent;
static uint32_t ls_wait[2];
static void ls_drum_stop(void){
    ls_rolls=0;
    for(int i=0;i<2;i++)if(ls_drums[i].left)ls_drums[i].left=CTL;
}
static void ls_drum_hit(int pitch,int velocity){
    static uint32_t serial;
    LS_Drum *d=&ls_drums[ls_drums[1].left<ls_drums[0].left];
    d->note.note=pitch;d->note.vel=velocity;d->note.age=++serial;
    sz_core_start(&d->state,ls_slot_for_voice(3),&d->note);
    d->left=LS_MS(1200);
}
static void ls_drum_mix(uint32_t n){
    if(!ls_drums[0].left&&!ls_drums[1].left)return;
    int32_t mono[CTL]={0};
    int16_t p[8];
    for(int i=0;i<8;i++)p[i]=sz_bank[ls_slot_for_voice(3)].e[i];
    for(int i=0;i<2;i++){
        LS_Drum *d=&ls_drums[i];
        if(!d->left)continue;
        d->left=d->left>n?d->left-n:0;
        int gain=d->note.vel*128;
        if(d->left<LS_MS(100))gain=gain*(int)d->left/LS_MS(100);
        sz_mod m={.amp0=d->note.env_out,.amp1=gain,.pitch16=d->note.note*16};
        sz_core_render(&d->state,p,&d->note,mono,n,&m);
        d->note.env_out=gain;
    }
    for(uint32_t i=0;i<n;i++){
        mix_l[i]+=mono[i]>>1;mix_r[i]+=mono[i]>>1;
    }
}
static int ls_elite_pads(uint16_t hits,const volatile uint8_t *velocity,uint32_t n){
    static const uint8_t pitch[16]={39,44,40,46,47,38,42,0,36,41,43,37,45,48,49,0};
    LS_View *v=&ls.v;
    uint16_t tap=hits&~ls_last_hits;
    ls_last_hits=hits;ls_rolls&=hits;
    if(!v->drums||v->page==L_BOOK||v->reset)ls_rolls=0;
    if(!(hits&0x8000)||v->drums)ls_brush_release();
    ls_accent&=hits;
    if(!v->drums||v->page==L_BOOK||v->reset)ls_accent=0;
    if(!tap&&!ls_rolls)return 0;
    if(v->reset){ls_reset_cancel();return 1;}
    if(v->page==L_BOOK)return 0;
    if(tap){ls_wake();ls_opening_skip();}
    if(!v->drums){
        for(int i=0;i<16;i++)if(tap>>i&1)ls_elite_control(i);
    }else if(tap&(1u<<7))ls_drum_stop();
    else{
        ls_accent|=tap&0x8000;
        ls_rolls|=tap&(3u<<13);
        for(int i=0;i<15;i++){
            if(!((tap|ls_rolls)>>i&1))continue;
            if(i>=13){
                uint32_t *wait=&ls_wait[i-13];
                if(!(tap>>i&1)&&*wait>n){*wait-=n;continue;}
                *wait=LS_UNIT/(2u*v->now.bpm);
            }
            ls_drum_hit(pitch[i],ls_accent?127:velocity[i]);
        }
    }
    return 1;
}

// Red for muted parts, dim for unavailable ones. A pending section blinks.
static void ls_elite_lamps(const LS_View *v,uint16_t hits,int blink){
    for(int i=0;i<16;i++){
        int r=0,g=0,b=0;
        if(hits>>i&1){r=30;g=32;b=24;}
        else if(v->drums){
            if(i==7||i==15)r=20;
            else if(i<8){g=8;b=14;}
            else{r=16;g=6;}
        }else if(i<5){
            b=i==v->chapter?36:5;g=b/2;
            if(v->queuedBar==ls_cut[i]&&blink){r=28;g=16;b=0;}
        }else if(i<8){
            r=i==5+v->now.palette?32:5;g=r/2;
        }else if(i<12){
            if(i>=8+v->now.parts)b=1;
            else if(v->now.muted>>(i-8)&1)r=18;
            else g=20;
        }else if(i==12){g=6;b=4;}
        else if(i==13)b=v->now.answer?28:3;
        else if(i==14)g=v->now.ambient?22:3;
        else{r=12;b=10;}
        padled_set(i,r,g,b);
    }
    padled_flush();
}
