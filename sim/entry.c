// SPDX-License-Identifier: AGPL-3.0-only
#include "../generator/engine.c"
#define ls_key key
#define ls_volume volume
#define ls_space space
#define ls_gesture gesture
#define ls_stop stop
#define ls_patch patch
#include "../firmware/river.c"
#include "../firmware/space_bus.h"
#include "../firmware/screen.c"

static uint16_t lcd[240*240];
static uint32_t idle_frames,display_frames;
static void tick_panel(uint32_t frames){
    if(idle_frames<5*FS)idle_frames+=frames;
    display_frames+=frames;
    ls_tick(frames);
#ifndef LS_FLASH_PANEL
    if(ls.v.reset==LS_ERASE)ls_reset_finish(1,0);
#endif
}
EX int title_count(void){return LS_TITLES;}
EX uint32_t start_mode(int id,int palette,int playback,int english){
    return ls_has_title(id)?ls_mode(id,palette,playback,english):0;
}
EX int boot(uint32_t seed,uint32_t mode){int rate=start();ls_cached_scene=-1;display_frames=idle_frames=0;ls_init(seed,mode);return rate;}
EX void input(int kind,int id,int value){
    idle_frames=0;
    if(kind==0)ls_turn(id,value);
    else if(kind==1)ls_button(id,value);
    else if(kind==2)ls_pad(id,value);
    else if(kind==3){ls_wake();ls_opening_skip();}
    else if(kind==4&&value)ls_opening_start();
    // The listening page has absolute sliders, unlike FM-1 encoders.
    else if(kind==5&&(unsigned)id<4&&value>=0&&value<=LS_FX_STEPS)
        ls_fx_set(&ls.v.now,id,value);
    else if(kind==6&&(unsigned)id<4&&value>=0&&value<=100)
        ls_arrange_knob(id,(value+2)/5);
    else if(kind==8&&!id&&(unsigned)value<=LS_AMB_HIGH){
        ls.v.now.ambLevel=value;
        ls_apply_ambience();
    }
    else if(kind==7&&(unsigned)id<4&&(unsigned)value<=127){
        ls.v.now.level[id]=value;
        ls_volume(id,value);
    }
}
static LS_Book transfer;
EX uint8_t *slot_data(void){ls_copy_book(&transfer);return (uint8_t *)&transfer;}
EX int slot_size(void){return sizeof transfer;}
EX int slot_load(void){
    // Earlier LS09 simulators stored Roam in byte 9 of a local favorite.
    // Ignore that preference on import only. Share links remain strict.
    for(int i=0;i<LS_PLACES;i++){
        uint8_t *p=transfer.slot[i].bytes;
        if((transfer.mask>>i&1)&&p[0]==1&&p[1]==2&&!p[2]&&!(p[9]&4))p[9]&=0x7fu;
    }
    return ls_restore_book(&transfer);
}
// Import one validated rendition into a fresh, isolated browser player.
// The user's local slots and live keyboard octave are not part of the link.
EX int open_take(void){
    LS_Take take;
    if(!ls_read_slot(&take,&transfer.slot[0]))return 0;
    ls_change(take);ls.random=take.seed;ls.hasPrev=0;
    return 1;
}
EX uint16_t *display(void){
    const LS_Take *choice=ls_choice();
    ls_picture(&ls.v,0,idle_frames>=5*FS,display_frames/(FS/10));
    for(int y=0;y<240;y+=16)ls_draw(&ls.v,choice,y,lcd+240*y,0);
    return lcd;
}
// Unobstructed landscape for the standalone listening page.
EX uint16_t *painting(void){
    ls_picture(&ls.v,0,0,display_frames/(FS/10));
    for(int i=0;i<240*240;i++)lcd[i]=ink_table[paper[i]];
    return lcd;
}
// Available after display() has rendered the code. Do not expose a stale URL.
EX const char *share_url(void){return ls.v.page==L_SHARE?qr_url:"";}
EX const char *part_name(unsigned t){return t<4?ls_part_name(&ls.v.now,t,ls.v.english):"";}
EX void render_once(void){ls.renderOnce=1;}
EX uint32_t status(int index){
    LS_View *v=&ls.v;
    switch(index){
    case 0:return ls_buttons(v);case 1:return ls_lamps(v);
    case 2:return v->now.id;case 3:return v->bar;
    case 4:return v->now.seed;case 5:return v->now.bpm;
    case 6:return v->now.palette;case 7:return v->now.parts;
    case 8:return v->step;case 9:return v->page;
    case 10:return v->reply;case 11:{
        int n=0;for(int i=0;i<LS_PLACES;i++)n+=(v->slots>>i)&1;
        return n;
    }
    case 12:return v->now.ambient;case 13:return v->done;
    case 14:return v->now.muted;case 15:return v->now.knob[0];
    case 16:return v->now.knob[1];case 17:return v->now.knob[2];
    case 18:return v->now.knob[3];case 19:return v->length;
    case 20:return ls_mode(v->now.id,v->now.palette,v->playback,v->english);
    case 21:return v->opening;
    case 22:return ls.live;
    case 23:return ls.cascade;
    case 24:case 25:case 26:case 27:return v->now.level[index-24];
    case 28:return v->page==L_PATCH;
    case 29:case 30:case 31:case 32:return v->now.patch[index-29];
    case 34:case 35:case 36:case 37:return ls.sounding[index-34];
    case 38:return ls_art_visible;
    case 39:return v->pick;case 40:return v->slots;
    case 41:return v->confirm;case 42:return v->revision;
    case 43:return v->now.answer;case 44:return v->oct+1;
    case 47:case 48:case 49:case 50:return v->now.fx[index-47];
    case 33:return v->now.ambLevel;
    case 51:return 2; // absolute arrangement + volume, LFO ambience, seven FX steps
    case 52:case 53:case 54:case 55:return ls_fx_position(&v->now,index-52);
    case 45:return v->playback;case 46:return ls.passes;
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
