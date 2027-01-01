// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
static int ls_updating,ls_restoring,locked,ota;
static struct {int ota_req,uboot_req;} usb;
static struct {int uboot;} ui;
static struct {int buttons,notes;} fm1_in;
static uint32_t fm1__lock(void){assert(!locked);locked=1;return 0;}
static void fm1__unlock(uint32_t x){assert(locked&&!x);locked=0;}
static uint8_t frame[512];
static uint32_t size;
static int ota_frame_get(const uint8_t **p,uint32_t *n){*p=frame;*n=size;return size!=0;}
static void ota_frame_done(void){size=0;}
static void ota_service(void){ota++;ota_frame_done();}
static void ed_begin(uint32_t cmd){ed_n=0;ed_b(cmd);}
static void ed_send(void){assert(!size&&!locked&&!ls_restoring);}
#include "../firmware/receive.h"
#include "../firmware/collection.c"

static void send(uint8_t cmd,int rc){
    frame[0]=125;frame[1]=70;frame[2]=76;frame[3]=cmd;
    memcpy(frame+4,ed_out,ed_n);size=4+ed_n;
    ls_usb_service();
    assert(ed_out[0]==cmd&&ed_out[1]==1&&ed_out[2]==rc);
}
static uint32_t snapshot(const LS_Book *expected){
    ed_n=0;ed_b(1);send(110,0);
    LS_Book book;
    assert(ed_unpack7(ed_out+8,ed_n-8,(uint8_t *)&book,sizeof book)==sizeof book);
    assert(!memcmp(expected,&book,sizeof book));
    assert(ed_bk_r32(ed_out+3)==st_crc32(&book,sizeof book));
    return ed_bk_r32(ed_out+3);
}
static void restore(LS_Book *next,uint32_t old,int rc,int corrupt){
    ed_n=0;ed_b(1);ed_bk_u32(old);ed_bk_u32(st_crc32(next,sizeof *next));
    ed_bk_pack((uint8_t *)next,sizeof *next);
    if(corrupt==1)ed_out[40]^=2;
    if(corrupt==2)ed_n--;
    send(111,rc);
}
int main(void){
    memset(nor,255,sizeof nor);limit=256;ls_scan();
    uint32_t mode=ls_mode(2,1,LS_NEXT_TITLE,1);
    ls_init(123,mode);
    LS_Book empty={0},all={.mask=255};
    uint32_t crc=snapshot(&empty);
    for(int i=0;i<8;i++){
        LS_Take take=ls.v.now;take.seed=0xff000001u+i;take.ambLevel=i%3;take.ambient=i%4;take.level[2]=i*9;ls_pack(&all.slot[i],&take);
    }
    restore(&all,crc,2,1);restore(&all,crc,1,2);
    LS_Book broken=all;broken.slot[7].bytes[LS_TITLE_OFFSET]=255;
    restore(&broken,crc,2,0);
    ls.v.reset=LS_ASK;restore(&all,crc,3,0);ls.v.reset=LS_IDLE;
    ls.v.play=1;restore(&all,crc,3,0);ls.v.play=0;
    ls.v.revision++;restore(&all,crc,3,0);ls_handled++;
    assert(!writes);restore(&all,crc,0,0);assert(writes==1);
    restore(&all,crc,5,0);
    crc=snapshot(&all);
    restore(&all,crc,0,0);assert(writes==1);
    assert(ls.v.playback==LS_NEXT_TITLE&&ls.v.english&&ls.v.now.seed==123);
    broken=all;broken.mask=127;restore(&broken,crc,2,0);
    broken=all;broken.slot[2].bytes[LS_SEED_OFFSET]^=1;limit=64;
    restore(&broken,crc,4,0);snapshot(&all);
    ls_scan();assert(ls_store.last.mode==mode&&ls_store.last.seed==123);
    assert(!memcmp(&all,&ls_store.book,sizeof all));
    for(int test=0;test<3;test++){
        ed_n=0;ed_b(1);ed_bk_u32(st_crc32(&all.slot[4],sizeof(LS_Slot)));
        ed_bk_pack(all.slot[4].bytes,sizeof(LS_Slot));
        if(!test)ed_out[12]^=2;
        ls.v.play=test==1;
        send(112,test==0?2:test==1?3:0);assert(ls_received==(test==2));
    }
    int before=writes;
    ls_play_received();assert(ls.v.play&&ls.v.bar==0&&ls_temporary&&!ls_received);
    assert(ls.v.now.ambLevel==1&&ls.v.now.level[2]==36);
    assert(ls.v.now.seed==0xff000005u&&ls.v.playback==LS_NEXT_TITLE&&ls.v.english);
    snapshot(&all);assert(writes==before);
    size=4;frame[3]=1;ls_usb_service();assert(ota==1);
    puts("USB collection: 8 slots, stale/corrupt data, transport, preferences and power loss OK");
}
