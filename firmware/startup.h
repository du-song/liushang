// SPDX-License-Identifier: AGPL-3.0-only
// The device journal and simulator use one versioned mode word. Seeds use
// all 32 bits, including zero. No transport, mutes or transient controls.
#pragma once
#include <stdint.h>
enum { LS_TITLES=16 };
#define LS_FORMAT 0x4c530100u
// Playback and language belong to this device only, never to a rendition.
enum { LS_REPEAT, LS_ROAM, LS_NEXT_TITLE, LS_PLAYBACK_COUNT };
#define LS_ENGLISH 0x200u
static inline unsigned ls_playback(uint32_t mode){return (mode>>6)&3u;}
static inline int ls_valid_mode(uint32_t mode){
    return (mode&~(LS_ENGLISH|255u))==LS_FORMAT && ls_playback(mode)<LS_PLAYBACK_COUNT &&
           ((mode>>4)&3)<3;
}
static inline uint32_t ls_mode(int id,int palette,int playback,int english){
    return LS_FORMAT|(unsigned)id|((unsigned)palette<<4)|((unsigned)playback<<6)|(english?LS_ENGLISH:0u);
}

// The eight fixed positions have the same representation on device and host.
enum { LS_PLACES=8 };
typedef struct {
    uint32_t seed;
    uint8_t id,palette,bpm,parts,knob[4],level[4],muted,patch[4];
    uint8_t ambient,answer,fx[4]; // zero follows the score, 1 is minimum
} LS_Take;
typedef struct { uint8_t bytes[22]; } LS_Slot;
typedef struct { LS_Slot slot[LS_PLACES]; uint32_t mask; } LS_Book;
_Static_assert(sizeof(LS_Book)==180,"eight portable slots and occupancy");
