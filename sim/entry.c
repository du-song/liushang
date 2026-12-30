// SPDX-License-Identifier: AGPL-3.0-only
#include "../web/engine.c"
#define ls_key key
#define ls_volume volume
#define ls_space space
#define ls_gesture gesture
#define ls_stop stop
#define ls_patch patch
#include "../firmware/river.c"
#include "../firmware/screen.c"

static uint16_t lcd[240*240];
static uint32_t idle_frames,display_frames;
static void tick_panel(uint32_t frames){
    if(idle_frames<5*FS)idle_frames+=frames;
    display_frames+=frames;
    ls_tick(frames);
}
EX int boot(uint32_t seed,uint32_t mode){int rate=start();ls_cached_scene=-1;display_frames=idle_frames=0;ls_init(seed,mode);return rate;}
EX void input(int kind,int id,int value){
    idle_frames=0;
    if(kind==0)ls_turn(id,value);
    else if(kind==1)ls_button(id,value);
    else if(kind==2)ls_pad(id,value);
    else if(kind==3){ls_wake();ls_opening_skip();}
    else if(kind==4&&value)ls_opening_start();
}
EX uint16_t *display(void){
    LS_Take *choice=ls.v.pick?&ls.book[ls.v.pick-1]:&ls.v.now;
    ls_picture(&ls.v,0,idle_frames>=5*FS,display_frames/(FS/10));
    for(int y=0;y<240;y+=16)ls_draw(&ls.v,choice,y,lcd+240*y,0);
    return lcd;
}
EX const char *part_name(unsigned t){return t<4?ls_part_name(&ls.v.now,t):"";}
EX uint32_t status(int index){
    LS_View *v=&ls.v;
    switch(index){
    case 0:return ls_buttons(v);case 1:return ls_lamps(v);
    case 2:return v->now.id;case 3:return v->bar;
    case 4:return v->now.seed;case 5:return v->now.bpm;
    case 6:return v->now.palette;case 7:return v->now.parts;
    case 8:return v->step;case 9:return v->page;
    case 10:return v->reply;case 11:return v->slots;
    case 12:return v->ambient;case 13:return v->done;
    case 14:return v->now.muted;case 15:return v->now.knob[0];
    case 16:return v->now.knob[1];case 17:return v->now.knob[2];
    case 18:return v->now.knob[3];case 19:return v->length;
    case 20:return ls_mode(v->now.id,v->now.palette,v->flow);
    case 21:return v->opening;
    case 22:return ls.live;
    case 23:return ls.cascade;
    case 24:case 25:case 26:case 27:return v->now.level[index-24];
    case 28:return v->page==L_PATCH;
    case 29:case 30:case 31:case 32:return v->now.patch[index-29];
    case 33:return ls.audition;
    case 34:case 35:case 36:case 37:return ls.sounding[index-34];
    case 38:return ls_art_visible;
    default:return 0;
    }
}
EX int32_t *process_audio(void){
    for(int i=0;i<128;i+=CTL){
        tick_panel(CTL);
        mix_block(pcm+2*i,CTL);
    }
    return pcm;
}
EX void advance(int frames){
    while(frames){int n=frames>128?128:frames;tick_panel(n); frames-=n;}
}
