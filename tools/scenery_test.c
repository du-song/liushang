// SPDX-License-Identifier: AGPL-3.0-only
// Standalone host test. No device symbols or audio state are involved.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/scenery.c"

static uint8_t first[240*240];
static uint16_t seal[39][22];

static void check_seal(int init){
    for(int row=0;row<39;row++)for(int col=0;col<22;col++){
        if((row==0||row==38)&&(col==0||col==21))continue;
        uint16_t pixel=ink_table[paper[(193+row)*240+8+col]];
        if(init)seal[row][col]=pixel;
        assert(seal[row][col]==pixel);
    }
}
int main(void){
    int high=0;
    uint32_t seed=0x534f4e47u;
    for(int pass=0;pass<8;pass++){
        for(int id=0;id<11;id++)for(int k=0;k<5;k++){
            ink_draw(id,k,seed);
            check_seal(!pass&&!id&&!k);
            memcpy(first,paper,sizeof first);
            int changed=0;
            uint32_t random_state=stroke_seed;
            for(int tick=0;tick<320;tick++){
                ink_motion(tick);
                assert(tiles<tile_limit);
                if(tiles>high)high=tiles;
                if(!changed&&memcmp(first,paper,192*240))changed=1;
                if(tick%15==0)check_seal(0);
            }
            assert(changed&&stroke_seed==random_state);
            ink_motion(UINT32_MAX);
            ink_motion(0);
            assert(memcmp(paper,first,sizeof first)==0);
        }
        seed=seed*1664525u+1013904223u;
    }
    printf("Motion: 440 scenes, peak %d / %d saved tiles, stable seal, no trails\n",high,tile_limit);
    return 0;
}
