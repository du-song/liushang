// SPDX-License-Identifier: AGPL-3.0-only
// The device journal and simulator use one versioned mode word. Seeds use
// all 32 bits, including zero. No transport, mutes or transient controls.
#pragma once
#include <stdint.h>
#define LS_FORMAT 0x4c530100u
static int ls_valid_mode(uint32_t mode){
    return (mode&0xffffff80u)==LS_FORMAT&&(mode&15)<14&&((mode>>4)&3)<3;
}
static uint32_t ls_mode(int id,int palette,int flow){
    return LS_FORMAT|(unsigned)id|((unsigned)palette<<4)|((unsigned)flow<<6);
}
