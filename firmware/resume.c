// SPDX-License-Identifier: AGPL-3.0-only
// Main loop only. Use the last two 4 KiB sectors of the BSP's firmware
// data area, below Felucca settings. Never erase an unknown sector.
#include "startup.h"
#define LS_JOURNAL 0xfa000u
#define LS_SECTOR 4096u
#define LS_BOOK_TAG 0x4c534202u
_Static_assert(FL_IN(LS_JOURNAL,2*LS_SECTOR,FL_XDATA1_LO,FL_XDATA1_HI),"resume outside XDATA");
typedef struct {uint32_t mode,seed,serial,crc;} LS_Record;
typedef struct {
    uint32_t tag,mode,seed,serial;
    LS_Book book;
    uint32_t reserved[14],crc;
} LS_BookPage;
typedef union {LS_Record row[16];LS_BookPage page;} LS_Page;
_Static_assert(sizeof(LS_Record)==16&&sizeof(LS_BookPage)==256,"aligned journal entries");
enum { LS_SLOTS=LS_SECTOR/sizeof(LS_Record) };
static struct {
    LS_Record last;
    LS_Book book;
    uint32_t bookSerial,mode,seed,since;
    int enabled,bank,bookBank,next[2],foreign[2];
} ls_store;
static uint32_t ls_address(int bank,int index){
    return LS_JOURNAL+bank*LS_SECTOR+index*sizeof(LS_Record);
}
static int ls_newer(uint32_t a,uint32_t b){return a!=b&&a-b<0x80000000u;}
static void ls_seen(LS_Record r,int b){
    if(!ls_store.last.mode||ls_newer(r.serial,ls_store.last.serial)){
        ls_store.last=r;ls_store.bank=b;
    }
}
static void ls_scan(void){
    memset(&ls_store,0,sizeof ls_store);
    if(!flash_ok)return;
    for(int b=0;b<2;b++){
        int known=0;
        LS_Page data;
        for(int i=0;i<LS_SLOTS;i+=16){
            if(st_read(ls_address(b,i),&data,sizeof data))return;
            LS_BookPage *p=&data.page;
            if(p->tag==LS_BOOK_TAG||p->tag==0x4c534201u){
                ls_store.next[b]=i+16;
                if(!ls_valid_mode(p->mode)||
                   p->crc!=st_crc32(p,sizeof *p-4u))continue;
                // Older pages prove ownership and supply startup settings only.
                if(p->tag!=LS_BOOK_TAG){
                    known=1;ls_seen((LS_Record){p->mode,p->seed,p->serial,0},b);continue;
                }
                if(!p->book.mask||p->book.mask>255)continue;
                known=1;
                if(!ls_store.book.mask||ls_newer(p->serial,ls_store.bookSerial)){
                    ls_store.book=p->book;ls_store.bookSerial=p->serial;ls_store.bookBank=b;
                }
                ls_seen((LS_Record){p->mode,p->seed,p->serial,0},b);
                continue;
            }
            for(int j=0;j<16;j++){
                LS_Record *r=&data.row[j];
                if((r->mode&r->seed&r->serial&r->crc)==0xffffffffu)continue;
                ls_store.next[b]=i+j+1;
                if(!ls_valid_mode(r->mode)||r->crc!=st_crc32(r,12))continue;
                known=1;ls_seen(*r,b);
            }
        }
        ls_store.foreign[b]=ls_store.next[b]!=0&&!known;
    }
    ls_store.enabled=1;
}
// Ordinary resume entries remain 16 bytes. A manual save or a bank switch
// with existing slots writes and verifies all eight in a single page.
static int ls_append(uint32_t mode,uint32_t seed,const LS_Book *save){
    if(!ls_store.enabled)return 0;
    int b=ls_store.bank;
    for(int attempt=0;attempt<2;attempt++,b=1-b){
        int full=save||(ls_store.book.mask&&b!=ls_store.bookBank);
        int i=ls_store.next[b];
        if(full)i=(i+15)&~15;
        if(ls_store.foreign[b]||i>=LS_SLOTS)continue;
        uint32_t at=ls_address(b,i),n=full?256u:16u;
        LS_Record r={mode,seed,ls_store.last.serial+1u,0};
        LS_Page data,check;
        if(full){
            LS_BookPage *p=&data.page;
            p->tag=LS_BOOK_TAG;p->mode=mode;p->seed=seed;p->serial=r.serial;
            p->book=save?*save:ls_store.book;
            memset(p->reserved,0,sizeof p->reserved);
            p->crc=st_crc32(p,sizeof *p-4u);
        }else{
            r.crc=st_crc32(&r,12);data.row[0]=r;
        }
        if(fl_write(at,(const uint8_t *)&data,n)||st_read(at,&check,n)||memcmp(&data,&check,n)){
            ls_store.enabled=0;
            return 0;
        }
        if(full){
            ls_store.book=data.page.book;ls_store.bookSerial=r.serial;ls_store.bookBank=b;
        }
        ls_store.next[b]=i+(full?16:1);
        ls_store.last=r;ls_store.bank=b;
        return 1;
    }
    return 0;
}
static void ls_remember(uint32_t mode,uint32_t seed,int quiet,uint32_t ms){
    if(!ls_store.enabled)return;
    if(mode!=ls_store.mode||seed!=ls_store.seed){
        ls_store.mode=mode;ls_store.seed=seed;ls_store.since=ms;
        return;
    }
    if(ms-ls_store.since<600u)return;
    int b=ls_store.bank,spare=1-b;
    // Never erase the last good snapshot. Only reclaim space while stopped.
    if(quiet&&ls_store.last.mode&&ls_store.next[b]>=2&&ls_store.next[spare]&&
       !ls_store.foreign[spare]&&(!ls_store.book.mask||ls_store.bookBank==b)){
        if(ls_erase_resume(ls_address(spare,0))){ls_store.enabled=0;return;}
        ls_store.next[spare]=0;
    }
    if(mode!=ls_store.last.mode||seed!=ls_store.last.seed)ls_append(mode,seed,0);
}
