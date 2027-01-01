// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// The device journal and simulator use one versioned mode word. Seeds use
// all 32 bits, including zero. No transport, mutes or transient controls.
#pragma once
#include <stdint.h>
enum { LS_TITLES=16, LS_TEXTURES=3, LS_AMBIENCES=4, LS_AMB_HIGH=2 };
_Static_assert(LS_TEXTURES<=16 && LS_AMBIENCES<=16,"four-bit catalogs");
_Static_assert(LS_TITLES>0 && LS_TITLES<=256,"one byte per title");
static inline int ls_has_title(unsigned id){return id<LS_TITLES;}
// Mode is distinct from journal tags. Keep all four fields contiguous.
#define LS_FORMAT 0x0000534cu
#define LS_ENGLISH 0x40000000u
enum { LS_REPEAT, LS_ROAM, LS_NEXT_TITLE, LS_PLAYBACK_COUNT };
static inline unsigned ls_mode_title(uint32_t mode){return (mode>>16)&255u;}
static inline unsigned ls_mode_palette(uint32_t mode){return (mode>>24)&15u;}
static inline unsigned ls_playback(uint32_t mode){return (mode>>28)&3u;}
static inline int ls_valid_mode(uint32_t mode){
    return (mode&0x8000ffffu)==LS_FORMAT && ls_playback(mode)<LS_PLAYBACK_COUNT &&
           ls_mode_palette(mode)<LS_TEXTURES;
}
static inline uint32_t ls_mode(int id,int palette,int playback,int english){
    if((unsigned)id>255u||(unsigned)palette>=16u||(unsigned)playback>=LS_PLAYBACK_COUNT)return 0;
    return LS_FORMAT|(id<<16)|(palette<<24)|(playback<<28)|(english?LS_ENGLISH:0u);
}

// The eight fixed positions have the same representation on device and host.
enum { LS_PLACES=8 };
typedef struct {
    uint32_t seed;
    uint8_t id,palette,bpm,parts,knob[4],level[4],muted,patch[4];
    uint8_t ambient,ambLevel,answer,fx[4]; // zero follows the score, 1 is minimum
} LS_Take;
// QR payload = first 22 bytes of a slot, verbatim. See docs/storage.md.
enum { LS_TAKE_FORMAT=2, LS_CORE_BYTES=22, LS_SLOT_BYTES=28,
       LS_TITLE_OFFSET=1, LS_SEED_OFFSET=4, LS_VOICE_OFFSET=8 };
typedef struct { uint8_t bytes[LS_SLOT_BYTES]; } LS_Slot;
typedef struct { LS_Slot slot[LS_PLACES]; uint32_t mask; } LS_Book;
_Static_assert(sizeof(LS_Book)==228,"eight portable slots and occupancy");
