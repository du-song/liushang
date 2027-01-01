// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#include "ls_voices.h"
#include "sim.h"
_Static_assert(LS_BANK_COUNT==NELEM(sz_bank),"wrong SiZhu bank");
#undef __attribute__
#define EX __attribute__((used, visibility("default")))
static int32_t pcm[256];
EX int start(void){host_tracks_init();song.g[G_RTYPE]=2;song.g[G_RSIZE]=90;return FS;}
EX void patch(int t,int p,int pan){
  trk_all_off(&trk[t]);
  int slot=ls_slot_for_voice(p);
  if(slot<0)return;
  host_preset(&trk[t],ENGI_SIZHU,slot);
  trk[t].p[P_PAN]=pan;
  trk[t].p[P_VOICE]=t==0?V_POLY:V_LEGATO;
  trk[t].p[P_GLIDE]=0; // selective, note-local slides use the model's K4
  // On Khoomei and Kouxian K2 controls the spectrum. Keep the native
  // values on these and on drum patches, which use it for strike position.
  if(p!=52 && p!=53 && p!=27 && p!=29 && p!=42)trk[t].p[P_E5]=0;
}
// Only the automatically played low Xun needs a long air envelope.
// A negative level restores the normal Xun preset for a manual key.
EX void xun_breath(int t,int level){
  int16_t *p=trk[t].p;
  p[P_ATK]=level<0?32:73;
  p[P_DEC]=level<0?90:75;
  p[P_SUS]=level<0?127:level;
  p[P_REL]=level<0?48:76;
  p[P_E5]=level<0?0:(level-48)/4;
  p[P_E6]=level<0?54:76-level/3;
}
EX void space(int amount,int scene,int level){
  for(int i=0;i<4;i++)trk[i].p[P_REV]=amount;
  am_scene=scene;am_level=level;
}
EX void volume(int t,int v){trk[t].p[P_LEVEL]=v;}
EX void key(int t,int k,int v){if(v)trk_note_on(&trk[t],k,v);else trk_note_off(&trk[t],k);}
EX void stop(int t){trk_all_off(&trk[t]);}
EX void gesture(int t,int k,int value){trk[t].p[P_E4+k]=value;}
EX int32_t* render(void){
  for(int i=0;i<128;i+=CTL)mix_block(pcm+2*i,CTL);
  return pcm;
}

// Choose the foreground player. The worklet orchestrates the other voices.
static unsigned state;
static int chance(int percent){
  state=state*1664525u+1013904223u;
  return (state>>16)%100 < percent;
}
static int previousLead;
EX int plan(int seed,int phase,int density,int variation,int ornament,int memory,int count,int focus){
  state=seed;
  int lead=phase==0?0:phase==1?1:phase==2?2:0;
  if (chance(variation)) lead=(state>>16)%3;
  if (focus>=0) lead=focus;
  else if (chance(memory/2)) lead=previousLead;
  previousLead=lead;
  return lead;
}
