// SPDX-License-Identifier: AGPL-3.0-only
// USB MIDI, FL namespace. Only the eight portable slots and occupancy mask
// cross this boundary. No raw flash addresses or device preferences.
enum { LS_BOOK_GET=110, LS_BOOK_PUT=111, LS_BOOK_VERSION=1 };
static uint32_t ls_handled;
static int ls_book_request(uint32_t cmd,const uint8_t *p,uint32_t n,LS_Book *out){
    if(!n||p[0]!=LS_BOOK_VERSION)return 1;
    uint32_t irq=fm1__lock();
    ls_copy_book(out);
    fm1__unlock(irq);
    if(cmd==LS_BOOK_GET)return n==1?0:1;
    if(cmd!=LS_BOOK_PUT||n!=11+sizeof(LS_Book)+(sizeof(LS_Book)+6)/7||p[5]>15||p[10]>15)return 1;
    if(ed_bk_r32(p+1)!=st_crc32(out,sizeof *out))return 5;
    LS_Book next;
    if(ed_unpack7(p+11,n-11,(uint8_t *)&next,sizeof next)!=sizeof next||
       ed_bk_r32(p+6)!=st_crc32(&next,sizeof next)||!next.mask||next.mask>255||
       (out->mask&~next.mask))return 2;
    for(int i=0;i<LS_PLACES;i++){
        LS_Take take;
        const LS_Slot empty={{0}};
        if(next.mask>>i&1){
            if(!ls_read_slot(&take,&next.slot[i]))return 2;
        }else if(memcmp(&empty,&next.slot[i],sizeof empty))return 2;
    }
    // No SPI or parsing with interrupts masked. Freeze only the stopped
    // player for the duration of the verified journal append.
    irq=fm1__lock();
    if(ls.v.play||ls.v.opening||ls.v.whites||ls.v.saveTime||ls.v.confirm||
       ls.cascade||ls.recTime||ls.v.revision!=ls_handled||ls_updating||
       usb.ota_req||usb.uboot_req||ui.uboot||fm1_in.buttons||fm1_in.notes){
        fm1__unlock(irq);
        return 3;
    }
    uint32_t mode=ls_mode(ls.v.now.id,ls.v.now.palette,ls.v.playback,ls.v.english);
    uint32_t seed=ls.v.now.seed;
    ls_restoring=1;
    fm1__unlock(irq);
    int ok=!memcmp(out,&next,sizeof next)||ls_append(mode,seed,&next);
    if(ok){
        ok=ls_restore_book(&next);
        *out=next;
    }
    irq=fm1__lock();
    ls_restoring=0;
    fm1__unlock(irq);
    return ok?0:4;
}
static void ls_usb_service(void){
    const uint8_t *p;
    uint32_t n;
    if(!ota_frame_get(&p,&n))return;
    if(n<4||p[0]!=ED_HDR0||p[1]!=ED_HDR1||p[2]!=ED_HDR2||
       (p[3]!=LS_BOOK_GET&&p[3]!=LS_BOOK_PUT)){
        ota_service();
        return;
    }
    uint32_t cmd=p[3];
    LS_Book out;
    int rc=ls_book_request(cmd,p+4,n-4,&out);
    ota_frame_done();
    ed_begin(cmd);
    ed_b(LS_BOOK_VERSION);
    ed_b(rc);
    if(!rc){
        ed_bk_u32(st_crc32(&out,sizeof out));
        if(cmd==LS_BOOK_GET)ed_bk_pack((const uint8_t *)&out,sizeof out);
    }
    ed_send();
}
