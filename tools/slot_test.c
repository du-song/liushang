// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/slot.h"
#include "../firmware/qr.h"
int main(void){
    LS_Take t={.seed=0x78563412,.palette=2,.parts=4,.bpm=160,.knob={100,0,41,99},
               .level={127,73,4,0},.muted=15,.ambient=3,.ambLevel=LS_AMB_HIGH,.answer=1},u={0};
    LS_Slot s;
    for(int i=0;i<256;i++){
        t.id=i;
        for(int j=0;j<4;j++)t.patch[j]=(i+67*j)&255;
        ls_pack(&s,&t);
        char prefix[LS_URL_MAX+1];
        int n=snprintf(prefix,sizeof prefix,"%s%x#",LS_SHARE_BASE,(unsigned)i);
        qr_prepare(&s);
        assert(!strncmp(qr_url,prefix,n)&&strlen(qr_url)==(size_t)n+LS_TOKEN_LEN);
        assert(strlen(qr_url)==(i<16?54u:55u)&&LS_URL_MAX==55&&QR_Q);
        if(i==0x45){
            static const uint8_t expected[]={0x02,0x45,0xa0,0x32,0x12,0x34,0x56,0x78,
                0x45,0x88,0xcb,0x0e,0xff,0xc9,0x84,0x80,0x64,0x40,0x6a,0x1c,0x00,0xb0};
            assert(sizeof s==28&&sizeof expected==22&&!memcmp(s.bytes,expected,sizeof expected));
        }
        assert(s.bytes[1]==i&&!memcmp(t.patch,s.bytes+8,4));
        assert(ls_unpack(&u,&s)&&!memcmp(&t,&u,sizeof t));
    }
    for(int pal=0;pal<16;pal++)for(int scene=0;scene<16;scene++)for(int level=0;level<3;level++){
        t.palette=pal;t.ambient=scene;t.ambLevel=level;
        memset(&s,255,sizeof s);
        ls_pack(&s,&t);
        assert(ls_unpack(&u,&s)&&!memcmp(&t,&u,sizeof t));
        for(int k=22;k<28;k++){
            assert(!s.bytes[k]);s.bytes[k]=1;
            assert(!ls_unpack(&u,&s));s.bytes[k]=0;
        }
        s.bytes[21]|=192;assert(!ls_unpack(&u,&s));
    }
    for(int fx=0;fx<4096;fx++){
        for(int j=0;j<4;j++){
            t.fx[j]=(fx>>(3*j))&7;
            t.knob[j]=(fx+j)%101;
            t.level[j]=(fx+j)&127;
        }
        t.answer=fx&1;t.parts=1+((fx>>1)&3);t.muted=(fx>>3)&15;
        ls_pack(&s,&t);
        assert(ls_unpack(&u,&s)&&!memcmp(&t,&u,sizeof t));
        assert((s.bytes[20]|((s.bytes[21]&15)<<8))==fx);
    }
    for(int i=0;i<256;i++){
        s.bytes[0]=i;
        assert(ls_unpack(&u,&s)==(i==LS_TAKE_FORMAT));
    }
    ls_pack(&s,&t);s.bytes[19]|=32;assert(!ls_unpack(&u,&s));
    ls_pack(&s,&t);s.bytes[16]|=127;assert(!ls_unpack(&u,&s));
    puts("Portable slot: full-byte title and instrument IDs, all 256 values OK");
}
