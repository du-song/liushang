// SPDX-License-Identifier: AGPL-3.0-only
// The ten outer keys duplicate the first ten black-key gestures.
static inline uint32_t ls_elite_notes(uint32_t notes,uint16_t outer){
    for(int i=0;i<10;i++)
        if(outer&(1u<<i))notes|=1u<<ls_black[i];
    return notes;
}
