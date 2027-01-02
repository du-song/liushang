// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Compiled after Felucca's core, audio, panel and graphics in the FM-1 build.
static void ls_key(int t,int k,int velocity){
    if(velocity)trk_note_on(&trk[t],k,velocity);
    else trk_note_off(&trk[t],k);
}
static void ls_volume(int t,int v){trk[t].p[P_LEVEL]=v;}
static void ls_gesture(int t,int k,int v){trk[t].p[P_E4+k]=v;}
static void ls_stop(int t){trk_all_off(&trk[t]);}
static void ls_space(int amount,int scene,int level){
    for(int t=0;t<4;t++)trk[t].p[P_REV]=amount;
    am_scene=scene;am_level=level;
}
_Static_assert(LS_BANK_COUNT==NELEM(sz_bank),"wrong SiZhu bank");
static void ls_patch(int t,int z,int pan){
    // The four tracks already own SiZhu memory. Only change the patch.
    // Match the sends used by both SiZhu's apply_preset_to and host_preset_values.
    static const uint8_t fx_default[]={0,24,28,36};
    int slot=ls_slot_for_voice(z);
    if(slot<0){ls_stop(t);return;}
    const preset_t *p=&ENGINES[ENGI_SIZHU]->presets[slot];
    track_t *track=&trk[t];
    trk_all_off(track);
    track->preset=slot;
    for(int i=0;i<8;i++)track->p[P_E0+i]=p->e[i];
    for(int i=0;i<4;i++){
        track->p[P_ATK+i]=p->env[i];
        track->p[P_DIST+i]=p->fx[i]?p->fx[i]-1:fx_default[i];
    }
    track->p[P_ED_FLT]=p->fenv;
    track->p[P_VOICE]=t?V_LEGATO:V_POLY;
    track->p[P_GLIDE]=0; track->p[P_PAN]=pan;
    if(z!=52&&z!=53&&z!=27&&z!=29&&z!=42)track->p[P_E5]=0;
}
#include "river.c"
#include "space_bus.h"
#if BOARD_SMK37
#include "elite.h"
static void smk_wheels(void);
static uint16_t ls_outer;
#endif
#include "receive.h"
#define INK_STORAGE cv_px
static volatile uint32_t ls_activity;
#include "screen.c"

// Only the audio ISR touches the player. Short sections in the foreground
// exchange controls and copy the display snapshot. Never wait for SPI there.
static volatile uint32_t ls_pressed,ls_released;
static volatile int16_t ls_steps[7];
static uint32_t ls_notes;
static volatile uint8_t ls_updating,ls_open_pending,ls_restoring;
static int32_t ls_initial_master;
static void ls_panel(void){
#if BOARD_SMK37
    smk_wheels();
#endif
    uint32_t released,pressed=fm1_input_edges(&released);
    // Publish button edges and encoder movement together.
    int delta[NE];
    for(int i=0;i<NE;i++)delta[i]=panel_enc(i);
    uint32_t irq=fm1__lock();
    ls_pressed|=pressed;ls_released|=released;
    if(pressed||released)ls_activity=fm1_ms;
    for(int i=0;i<NE;i++)if(delta[i]){
        ls_activity=fm1_ms;
        ls_steps[i]=ls_bound(ls_steps[i]+delta[i],-64,64);
    }
    fm1__unlock(irq);
}
static void ls_audio(uint32_t n){
    if(ls_restoring)return;
    if(ls_updating){
#if BOARD_SMK37
        ls_drum_stop();
        ls_last_hits=smk_hits;
        midi_bend_target[0]=0;
#endif
        ls_reset_cancel();
        // The update path already sends all notes off. Never resume a partial greeting.
        ls_open_pending=0;
        ls.fxTime=ls.homeTime=ls.recTime=ls.v.saveTime=ls.cascade=ls.brushHeld=ls.live=ls.v.brushKey=0;
        if(ls.v.opening)ls.v.opening=ls.v.flash[0]=0;
        return;
    }
    if(ls_open_pending){
        ls_open_pending=0;
        if(!fm1_in.buttons&&!fm1_in.notes&&!usb.ota_req&&!usb.uboot_req)ls_opening_start();
    }
    if(ls_received){ls_play_received();ls_activity=fm1_ms;}
    static int32_t last_master;
    int32_t delta=master_knob-last_master;
    if(delta>256||delta< -256){last_master=master_knob;ls_activity=fm1_ms;ls_wake();}
    if(ls.v.opening){
        int32_t d=master_knob-ls_initial_master;
        if(d>256||d< -256||usb.ota_req||usb.uboot_req)ls_opening_skip();
    }
    uint32_t pressed=ls_pressed,released=ls_released;
    ls_pressed=ls_released=0;
#if BOARD_SMK37
    for(int i=SMK_BTN_KNOB_BANK;i<=SMK_BTN_RIGHT;i++)
        if(pressed>>i&1)ls_elite_switch(i);
#endif
    if(pressed||released){
        for(int i=0;i<NB;i++){
            uint32_t mask=1u<<panel.btn[i];
            if(pressed&mask)ls_button(i,1);
            if(released&mask)ls_button(i,0);
        }
    }
    for(int i=0;i<7;i++)if(ls_steps[i]){
        int steps=ls_steps[i];ls_steps[i]=0;
        if(i==2&&ls.v.page!=L_BOOK)ls_temporary=0;
        ls_turn(i,steps);
    }
#if BOARD_SMK37
    uint32_t notes=fm1_in.knotes;
    uint16_t outer=smk_outer,edges=outer^ls_outer;
    ls_outer=outer;
    if(edges)ls_activity=fm1_ms;
    for(int i=0;i<10;i++)if(edges>>i&1){
        int k=i<5?i:27+i;
        ls_elite_key(k,(outer>>i)&1,fm1_in.key_vel[k]);
    }
    uint32_t changed=notes^ls_notes;
    ls_notes=notes;
    if(changed)ls_activity=fm1_ms;
    if(changed)for(int i=0;i<27;i++)if(changed>>i&1)
        ls_elite_key(i+5,(notes>>i)&1,fm1_in.key_vel[i+5]);
    if(ls_elite_pads(smk_hits,smk_hit_vel,n))ls_activity=fm1_ms;
    if(ls_elite_faders(fm1_in.fader,fm1_in.frames>=300))ls_activity=fm1_ms;
    ls_drum_mix(n);
#else
    uint32_t notes=fm1_in.notes;
    uint32_t changed=notes^ls_notes;
    ls_notes=notes;
    if(changed)ls_activity=fm1_ms;
    if(changed)for(int k=0;k<27;k++)if(changed>>k&1)ls_pad(k,(notes>>k)&1);
#endif
    ls_tick(n);
#if BOARD_SMK37
    // Only bend a manually played lead. The ordinary MIDI wheel router
    // stays gated along with the host's keyboard.
    midi_bend_target[0]=ls.v.whites?smk_bend14/16:0;
    if(ls.v.whites)ls_gesture(0,1,smk_modw);
    else if(!ls.sounding[0]&&!ls.live)ls_gesture(0,1,0);
#endif
}
#if !BOARD_SMK37
static int ls_erase_resume(uint32_t off){
    uint32_t irq=irq_save(),took;
    audio_silence();
    fm1__led_lines(0);
    int rc=fl_erase4k(off,&took);
    irq_restore(irq);
    return rc;
}
#include "resume.c"
#include "collection.c"
#endif
static void ls_boot(void){
#if !BOARD_SMK37
    led_pos_init();
#endif
    ls_initial_master=master_knob;
    song.g[G_RTYPE]=2;song.g[G_RSIZE]=90;
#if BOARD_SMK37
    // Keep the scanner's pad path independent of all 37 key contacts.
    smk_drum_mode=1;
    ls_init(ls_hash(fm1_ticks() ^ ((uint32_t)master_knob<<12)),0);
#else
    ls_scan();
    uint32_t seed=ls_store.last.mode?ls_store.last.seed:ls_hash(fm1_ticks() ^ ((uint32_t)master_knob<<12));
    ls_init(seed,ls_store.last.mode);
    if(!ls_restore_book(&ls_store.book))ls_failed(LS_INVALID_BOOK,0);
#endif
}
static uint16_t ls_stripe[240*16] __attribute__((section(".pool")));
static void ls_update_seal(void){
    lcd_sync();
    ls_seal_pack(ls_stripe,T_BG);
    lcd_blit(LS_SEAL_X,LS_SEAL_Y,LS_SEAL_W,LS_SEAL_H,ls_stripe);
    lcd_sync();
}
static void ls_frame(void){
    static uint32_t last,reported;
#if !BOARD_SMK37
    static LS_Book pending;
#endif
    static uint8_t opening;
    if(ls_open_pending||fm1_ms-last<(opening?48u:95u))return;
    last=fm1_ms;
    LS_View view;
    LS_Take choice;
    uint32_t irq=fm1__lock();
#if BOARD_SMK37
    // Only the session book exists. Never probe the FM-1 journal or claim durability.
    if(ls.v.reset==LS_ERASE){
        ls_reset_finish(1,0);
        reported=ls.v.revision;
    }
    if(ls.v.revision!=reported){
        reported=ls.v.revision;
        ls_tip(L_TEMP,ls.v.savedSlot);
    }
    view=ls.v;
    choice=*ls_choice();
    fm1__unlock(irq);
    opening=!!view.opening;
    uint32_t buttons=ls_buttons(&view);
    for(int i=0;i<NB;i++)fm1_led_key(panel.btn[i],i==B_PLAY?view.play:(buttons>>i)&1);
    fm1_led_key(SMK_BTN_KNOB_BANK,view.page==L_PATCH);
    fm1_led_key(SMK_BTN_FADER_BANK,view.levels);
    fm1_led_key(SMK_BTN_LEFT,!view.drums);
    fm1_led_key(SMK_BTN_RIGHT,view.drums);
    ls_elite_lamps(&view,smk_hits,(fm1_ms/300u)&1);
#else
    if(ls.v.reset==LS_ERASE){
        // Never erase during transport, firmware update, or a USB restore.
        int ready=!ui.uboot&&!ls_updating&&!usb.ota_req&&!usb.uboot_req&&
            !ls_received&&!ls.v.play&&!ls.v.whites&&!ls.cascade&&!ls_pressed&&!fm1_in.notes;
        if(ready){
            ls_restoring=1;
            fm1__unlock(irq);
            int ok=ls_reset_journal();
            irq=fm1__lock();
            ls_reset_finish(ok,ls_store.error);
            ls_handled=reported=ls.v.revision;
            ls_temporary=1;
            ls_restoring=0;
        }else ls_reset_cancel();
    }
    view=ls.v;
    choice=*ls_choice();
    int brushing=ls.cascade;
    if(view.revision!=ls_handled&&view.revision!=reported){ls_copy_book(&pending);ls_temporary=0;}
    int preview=ls_temporary;
    fm1__unlock(irq);
    opening=!!view.opening;
    if(!ui.uboot&&!ls_updating&&!usb.ota_req){
        uint32_t mode=ls_mode(view.now.id,view.now.palette,view.playback,view.english);
        int quiet=!opening&&!brushing&&!view.play&&!view.whites&&!view.saveTime&&fm1_ms-ls_activity>1000u;
        if(view.revision!=ls_handled&&(view.revision!=reported||quiet)){
            int ok=ls_append(mode,view.now.seed,&pending);
            // A full journal can be reclaimed only on a quiet frame.
            if(ok||!ls_store.enabled)ls_handled=view.revision;
            if(ok||reported!=view.revision){
                reported=view.revision;
                irq=fm1__lock();
                if(ls.v.revision==view.revision){
                    ls_tip(ok?L_SAVED:L_TEMP,ok?view.savedSlot:ls_store.error);
                    if(!ok)ls.v.toast=LS_MS(5000);
                    view.msg=ls.v.msg;view.toast=ls.v.toast;view.msgValue=ls.v.msgValue;
                }
                fm1__unlock(irq);
            }
        }
        if(!preview)ls_remember(mode,view.now.seed,quiet,fm1_ms);
    }
    uint8_t leds[FM1_NCOL]={0};
    uint32_t buttons=ls_buttons(&view),keys=ls_lamps(&view);
    for(int i=0;i<NB;i++)if(i!=B_PLAY)led_put(leds,panel.btn[i],(buttons>>i)&1);
    if(view.play)leds[8]|=2;
    for(int k=0;k<27;k++)led_put(leds,14+k,(keys>>k)&1);
    if(!fm1_led_anim_on())for(int i=0;i<FM1_NCOL;i++)fm1_led[i]=leds[i];
#endif
    ls_picture(&view,ui.uboot,fm1_ms-ls_activity>=5000u,fm1_ms/100u);
    for(int y=0;y<240;y+=16){
        lcd_sync();
        ls_draw(&view,&choice,y,ls_stripe,ui.uboot);
        for(int i=0;i<240*16;i++)ls_stripe[i]=(ls_stripe[i]>>8)|(ls_stripe[i]<<8);
        lcd_blit(0,y,240,16,ls_stripe);
        ls_panel();
    }
}
