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
// At dusk only the skiff and the single eave lamp have warm reflections.
// Count actual pigment on the water after folding the composition back.
static void check_dusk(int k){
    int warm=0;
    for(int y=174;y<240;y++)for(int x=0;x<240;x++){
        int c=night_pixel(x,y);
        if(c<192||c>220)continue;
        int boat=36+k*31,hall=116+wind/2;
        if(ia(x-boat)<=11&&y<=190)continue;
        if(k==0)assert(ia(x-(hall-3))<=6 && y<=195);
        if(k==1&&x<hall-5)assert(ia(x-(hall-37))<=6 && y<=195);
        warm++;
    }
    if(k>=2)assert(warm>0);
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
                if(id==4&&tick%8==0)check_dusk(k);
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
