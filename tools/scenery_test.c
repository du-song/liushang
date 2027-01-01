// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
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
// Work in the original coordinates on either orientation of the painting.
static void check_crossing(void){
    const int center=87+wind/4;
    for(int side=-1;side<=1;side+=2){
        int foot=center+side*52;
        // Each abutment sits on dark stone continuously to the screen edge.
        for(int x=foot;x>=0&&x<240;x+=side)
            assert(scene_pixel(x,169)<80);
        for(int y=165;y<=172;y++)
            assert(scene_pixel(foot,y)<80);
    }
    assert(scene_pixel(center,169)>90);
}
static void check_waterfall(void){
    int h=level-falls_y();
    // Follow the light core all the way down, including the spray.
    for(int j=0;j<=h;j++)
        assert(scene_pixel(jet(j,h),falls_y()+j)>111);
    // With the birds frozen the only moving pixels above the pool must
    // stay within the stream or the narrow patch of spray at its foot.
    flight.n=0;
    ink_motion(380);memcpy(first,paper,sizeof first);
    ink_motion(381);
    int falling=0;
    for(int y=0;y<level;y++)for(int x=0;x<240;x++){
        int p=240*y+(flipped?239-x:x);
        if(paper[p]==first[p])continue;
        int j=y-falls_y();
        assert(j>=0);
        if(y<level-11)falling++;
        assert(ia(x-jet(j,h))<=(y<level-11?2*falls_width():32));
    }
    assert(falling>=5*falls_width());
}
// At dusk only the skiff and the single eave lamp have warm reflections.
// Count actual pigment on the water after folding the composition back.
static void check_dusk(int k){
    assert(crescent_y()-(16+k)>=48);
    int warm=0,cool=0;
    for(int y=174;y<240;y++)for(int x=0;x<240;x++){
        int c=scene_pixel(x,y);
        if(c>=224){
            assert(ia(x-crescent_x())<=24);
            cool++;
        }
        if(c<192||c>220)continue;
        int boat=36+k*31,hall=116+wind/2;
        if(ia(x-boat)<=11&&y<=190)continue;
        if(k==0)assert(ia(x-(hall-3))<=6 && y<=195);
        if(k==1&&x<hall-5)assert(ia(x-(hall-37))<=6 && y<=195);
        warm++;
    }
    assert(cool>0);
    if(k>=2)assert(warm>0);
}
// Flood from open sky around an isolated silhouette. A blank pixel enclosed
// by feathers cannot be reached from outside, even for just one wing beat.
static void check_wings(void){
    const int sizes[]={10,13,18};
    int queue[64*64],step[]={1,-1,240,-240};
    for(int k=0;k<3;k++)for(int t=0;t<132;t++){
        memset(paper,191,sizeof paper);
        goose(t,120,120,sizes[k],0);
        int count=1;
        queue[0]=88*240+88;
        paper[queue[0]]=190;
        for(int j=0;j<count;j++)for(int dir=0;dir<4;dir++){
            int n=queue[j]+step[dir],x=n%240,y=n/240;
            if(x<88||x>=152||y<88||y>=152||paper[n]!=191)continue;
            paper[n]=190;queue[count++]=n;
        }
        for(int y=88;y<152;y++)for(int x=88;x<152;x++)
            assert(paper[240*y+x]!=191);
    }
}
int main(void){
    check_wings();
    int high=0,peak=0;
    uint32_t seed=0x534f4e47u;
    for(int pass=0;pass<8;pass++){
        for(int id=0;id<INK_TITLES;id++)for(int k=0;k<5;k++){
            ink_draw(id,k,seed);
            check_seal(!pass&&!id&&!k);
            memcpy(first,paper,sizeof first);
            int changed=0;
            uint32_t random_state=stroke_seed;
            for(int tick=0;tick<320;tick++){
                ink_motion(tick);
                assert(tiles<tile_limit);
                assert(traces<trace_limit);
                if(traces>peak)peak=traces;
                if(tiles>high)high=tiles;
                if(!changed&&memcmp(first,paper,192*240))changed=1;
                if(tick%15==0)check_seal(0);
                if(id==4&&tick%8==0)check_dusk(k);
                if(id==8){
                    // The wet tie stays on the lip and stone in every pose.
                    for(int y=162;y<178;y++)for(int x=flask_x()-17;x<=flask_x()-4;x++){
                        int at=y*240+(flipped?239-x:x);
                        assert(paper[at]==first[at]);
                    }
                }
            }
            assert(changed&&stroke_seed==random_state);
            ink_motion(UINT32_MAX);
            ink_motion(0);
            assert(memcmp(paper,first,sizeof first)==0);
            if(id==0)check_crossing();
            if(id==7)check_waterfall();
        }
        seed=seed*1664525u+1013904223u;
    }
    printf("Motion: 640 scenes, peak %d / %d saved tiles, %d / %d rain pixels, stable seal, no trails\n",high,tile_limit,peak,trace_limit);
    return 0;
}
