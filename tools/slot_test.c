// SPDX-License-Identifier: AGPL-3.0-only
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/slot.h"
int main(void){
    LS_Take t={.seed=0x78563412,.palette=2,.parts=4,.bpm=160,.knob={100,0,41,99},
               .level={127,73,4,0},.muted=15,.ambient=3,.flow=1,.answer=1},u={0};
    LS_Slot s;
    for(int i=0;i<256;i++){
        t.id=i;
        for(int j=0;j<4;j++)t.patch[j]=(i+67*j)&255;
        ls_pack(&s,&t);
        assert(s.bytes[7]==i&&!memcmp(t.patch,s.bytes+18,4));
        assert(ls_unpack(&u,&s)&&!memcmp(&t,&u,sizeof t));
    }
    puts("Portable slot: full-byte title and instrument IDs, all 256 values OK");
}
