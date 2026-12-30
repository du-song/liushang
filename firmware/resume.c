// SPDX-License-Identifier: AGPL-3.0-only
// Main loop only. Use the last two 4 KiB sectors of the BSP's firmware
// data area, below Felucca settings. Never erase an unknown sector.
#include "startup.h"
#define LS_JOURNAL 0xfa000u
#define LS_SECTOR 4096u
_Static_assert(FL_IN(LS_JOURNAL,2*LS_SECTOR,FL_XDATA1_LO,FL_XDATA1_HI),"resume outside XDATA");
typedef struct {uint32_t mode,seed,serial,crc;} LS_Record;
_Static_assert(sizeof(LS_Record)==16,"one page holds 16 whole journal entries");
enum { LS_SLOTS=LS_SECTOR/sizeof(LS_Record) };
static struct {
    LS_Record last;
    uint32_t mode,seed,since;
    int enabled,bank,next[2],foreign[2];
} ls_store;
static uint32_t ls_address(int bank,int index){
    return LS_JOURNAL+bank*LS_SECTOR+index*sizeof(LS_Record);
}
static int ls_record_valid(const LS_Record *r){
    return ls_valid_mode(r->mode)&&r->crc==st_crc32(r,12);
}
static void ls_scan(void){
    memset(&ls_store,0,sizeof ls_store);
    if(!flash_ok)return;
    for(int b=0;b<2;b++){
        int known=0;
        LS_Record page[16];
        for(int i=0;i<LS_SLOTS;i+=16){
            if(st_read(ls_address(b,i),page,sizeof page))return;
            for(int j=0;j<16;j++){
                LS_Record *r=&page[j];
                if((r->mode&r->seed&r->serial&r->crc)==0xffffffffu)continue;
                ls_store.next[b]=i+j+1;
                if(!ls_record_valid(r))continue;
                known=1;
                uint32_t diff=r->serial-ls_store.last.serial;
                if(!ls_store.last.mode||(diff&&diff<0x80000000u)){
                    ls_store.last=*r;ls_store.bank=b;
                }
            }
        }
        // A good CRC establishes ownership even after a torn later entry.
        ls_store.foreign[b]=ls_store.next[b]!=0&&!known;
    }
    ls_store.enabled=1;
}
// Keep an erased bank in reserve. Erases only run while stopped, after
// at least one checked commit in the opposite bank. A torn append costs a
// slot, and an invalid CRC leaves the previous sequence in charge.
static void ls_remember(uint32_t mode,uint32_t seed,int quiet,uint32_t ms){
    if(!ls_store.enabled)return;
    if(mode!=ls_store.mode||seed!=ls_store.seed){
        ls_store.mode=mode;ls_store.seed=seed;ls_store.since=ms;
        return;
    }
    if(ms-ls_store.since<600u)return;
    int b=ls_store.bank,spare=1-b;
    if(quiet&&ls_store.last.mode&&ls_store.next[b]>=2&&ls_store.next[spare]&&!ls_store.foreign[spare]){
        if(ls_erase_resume(ls_address(spare,0))){ls_store.enabled=0;return;}
        ls_store.next[spare]=0;
    }
    if(mode==ls_store.last.mode&&seed==ls_store.last.seed)return;
    if(ls_store.foreign[b]||ls_store.next[b]>=LS_SLOTS)b=spare;
    if(ls_store.foreign[b]||ls_store.next[b]>=LS_SLOTS)return;
    uint32_t at=ls_address(b,ls_store.next[b]);
    LS_Record record={mode,seed,ls_store.last.serial+1u,0},check;
    record.crc=st_crc32(&record,12);
    if(fl_write(at,(const uint8_t *)&record,sizeof record)||
       st_read(at,&check,sizeof check)||memcmp(&record,&check,sizeof record)){
        ls_store.enabled=0;
        return;
    }
    ls_store.next[b]++;
    ls_store.last=record;
    ls_store.bank=b;
}
