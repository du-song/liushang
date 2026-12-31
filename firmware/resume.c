// SPDX-License-Identifier: AGPL-3.0-only
// Main loop only. Use the last two 4 KiB sectors of the BSP's firmware
// data area, below Felucca settings. Unknown sectors require explicit local reset confirmation.
#include "startup.h"
#define LS_JOURNAL 0xfa000u
#define LS_SECTOR 4096u
#define LS_OLD_BOOK_TAG 0x4c534201u
#define LS_WIDE_BOOK_TAG 0x4c534202u
#define LS_BOOK_TAG 0x4c534204u
_Static_assert(FL_IN(LS_JOURNAL,2*LS_SECTOR,FL_XDATA1_LO,FL_XDATA1_HI),"resume outside XDATA");
typedef struct {uint32_t mode,seed,serial,crc;} LS_Record;
typedef struct {
    uint32_t tag,mode,seed,serial;
    LS_Book book;
    uint32_t reserved[2],crc;
} LS_BookPage;
typedef struct {
    uint32_t tag,mode,seed,serial;
    uint8_t slot[LS_PLACES][LS_CORE_BYTES];
    uint32_t mask,reserved[14],crc;
} LS_OldPage;
// Read-only import of the two-write development format.
typedef struct {
    uint32_t tag,mode,seed,serial;
    uint8_t slot[LS_PLACES][32];
    uint32_t mask,reserved[2],crc;
} LS_WidePage;
enum { LS_PAGE_BYTES=256, LS_BOOK_ROWS=sizeof(LS_BookPage)/sizeof(LS_Record) };
typedef union {LS_Record row[16];LS_BookPage page;LS_OldPage old;LS_WidePage wide;} LS_Page;
_Static_assert(sizeof(LS_Record)==16&&sizeof(LS_BookPage)==LS_PAGE_BYTES&&
               sizeof(LS_OldPage)==256&&sizeof(LS_WidePage)==288,
               "aligned journal entries");
// Reserve two rows at the end of the outgoing bank. The second permits
// retrying an interrupted intent without rewriting programmed NOR bits.
#define LS_ROTATE_TAG 0x4c535200u
enum { LS_SLOTS=LS_SECTOR/sizeof(LS_Record), LS_DATA_ROWS=LS_SLOTS-2 };
static struct {
    LS_Record last;
    LS_Book book;
    uint32_t bookSerial,mode,seed,since;
    int enabled,bank,bookBank,next[2],foreign[2];
    uint8_t error;
} ls_store;
// Foreground only. The flash driver switches XIP off and rejects sources
// outside SRAM. Keep even constant probes in a writable transfer buffer.
static uint32_t ls_tx[LS_PAGE_BYTES/4];
enum { LS_NO_FLASH=10, LS_SCAN_READ=20, LS_ERASE_IO=30, LS_PROG_IO=40,
       LS_VERIFY_READ=50, LS_NOT_BLANK=60, LS_MISMATCH=61, LS_INVALID_BOOK=62,
       LS_RESCAN=63, LS_FOREIGN=64, LS_FULL=65, LS_BAD_RANGE=66 };
static int ls_failed(int stage,int rc){
    ls_store.enabled=0;
    ls_store.error=stage+(rc<0&&rc>=-9?-rc:rc?9:0);
    return 0;
}
static uint32_t ls_address(int bank,int index){
    return LS_JOURNAL+bank*LS_SECTOR+index*sizeof(LS_Record);
}
static int ls_newer(uint32_t a,uint32_t b){return a!=b&&a-b<0x80000000u;}
static void ls_seen(LS_Record r,int b){
    if(!ls_store.last.mode||ls_newer(r.serial,ls_store.last.serial)){
        ls_store.last=r;ls_store.bank=b;
    }
}
// The first word of a torn program can still have ones where a zero
// was intended. Any zero outside that pattern excludes our write.
static int ls_torn_first(uint32_t expected,uint32_t actual,int rows){
    if(expected!=LS_BOOK_TAG&&!ls_valid_mode(expected))return 0;
    return rows<=(expected==LS_BOOK_TAG?LS_BOOK_ROWS:1)&&(actual&expected)==expected;
}
static void ls_scan(void){
    memset(&ls_store,0,sizeof ls_store);
    if(!flash_ok){ls_failed(LS_NO_FLASH,0);return;}
    LS_Record intent[2]={{0}};
    uint32_t head[2]={0};
    for(int b=0;b<2;b++){
        int known=0,skip=0;
        LS_Page data;
        for(int i=0;i<LS_SLOTS;i+=16){
            int first=skip;skip=0;
            int rc=st_read(ls_address(b,i),&data,LS_PAGE_BYTES);
            if(rc){ls_failed(LS_SCAN_READ,rc);return;}
            LS_BookPage *p=&data.page;
            if(!i)head[b]=p->tag;
            if(!first&&(p->tag==LS_BOOK_TAG||p->tag==LS_OLD_BOOK_TAG||p->tag==LS_WIDE_BOOK_TAG)){
                ls_store.next[b]=i+LS_BOOK_ROWS;
                if(p->tag==LS_BOOK_TAG){
                    if(p->crc!=st_crc32(p,sizeof *p-4u))continue;
                }else if(p->tag==LS_WIDE_BOOK_TAG){
                    skip=(sizeof data.wide-LS_PAGE_BYTES)/sizeof(LS_Record);
                    if(i+16+skip>LS_DATA_ROWS){ls_store.next[b]=LS_SLOTS;continue;}
                    ls_store.next[b]+=skip;
                    rc=st_read(ls_address(b,i+16),(uint8_t *)&data+LS_PAGE_BYTES,sizeof data.wide-LS_PAGE_BYTES);
                    if(rc){ls_failed(LS_SCAN_READ,rc);return;}
                    if(data.wide.crc!=st_crc32(&data.wide,sizeof data.wide-4u))continue;
                    // Compact forwards. Do not discard a nonzero future field.
                    int extra=0;
                    for(int k=0;k<LS_PLACES;k++){
                        const uint8_t *src=(const uint8_t *)&data+16+k*32;
                        for(int j=LS_SLOT_BYTES;j<32;j++)extra|=src[j];
                        for(int j=0;j<LS_SLOT_BYTES;j++)p->book.slot[k].bytes[j]=src[j];
                    }
                    if(extra){ls_failed(LS_INVALID_BOOK,0);return;}
                    p->book.mask=data.wide.mask;
                }else{
                    if(data.old.crc!=st_crc32(&data.old,sizeof data.old-4u))continue;
                    // Expand backwards because the two representations share SRAM.
                    uint32_t mask=data.old.mask;
                    for(int k=LS_PLACES-1;k>=0;k--){
                        uint8_t *dst=p->book.slot[k].bytes;
                        const uint8_t *src=(const uint8_t *)&data+16+k*LS_CORE_BYTES;
                        for(int j=LS_CORE_BYTES-1;j>=0;j--)dst[j]=src[j];
                        memset(dst+LS_CORE_BYTES,0,LS_SLOT_BYTES-LS_CORE_BYTES);
                    }
                    p->book.mask=mask;
                }
                if(!ls_valid_mode(p->mode))continue;
                if(!p->book.mask||p->book.mask>255)continue;
                known=1;
                if(!ls_store.book.mask||ls_newer(p->serial,ls_store.bookSerial)){
                    ls_store.book=p->book;ls_store.bookSerial=p->serial;ls_store.bookBank=b;
                }
                ls_seen((LS_Record){p->mode,p->seed,p->serial,0},b);
                continue;
            }
            for(int j=first;j<16;j++){
                LS_Record *r=&data.row[j];
                if((r->mode&r->seed&r->serial&r->crc)==0xffffffffu)continue;
                ls_store.next[b]=i+j+1;
                if(r->crc!=st_crc32(r,12))continue;
                if(i+j>=LS_DATA_ROWS&&r->mode==(LS_ROTATE_TAG|(1u-b))){
                    intent[b]=*r;
                    continue;
                }
                if(!ls_valid_mode(r->mode))continue;
                known=1;ls_seen(*r,b);
            }
        }
        ls_store.foreign[b]=ls_store.next[b]!=0&&!known;
    }
    // Only the current generation can vouch for an interrupted first
    // program in its previously blank spare. Keep the good bank intact.
    int b=ls_store.bank,spare=1-b;
    if(ls_store.last.mode&&intent[b].mode&&intent[b].serial==ls_store.last.serial&&
       ls_store.foreign[spare]&&ls_torn_first(intent[b].seed,head[spare],ls_store.next[spare])){
        ls_store.foreign[spare]=0;
        ls_store.next[spare]=LS_SLOTS; // wait for quiet reclaim before retry
    }
    ls_store.enabled=1;
}
static int ls_program(uint32_t at,const void *data,uint32_t n){
    uint32_t check[LS_PAGE_BYTES/4];
    if(n>sizeof ls_tx||!FL_IN(at,n,LS_JOURNAL,LS_JOURNAL+2*LS_SECTOR))
        return ls_failed(LS_BAD_RANGE,0);
    memcpy(&ls_tx,data,n);
    int rc=fl_write(at,(const uint8_t *)&ls_tx,n);
    if(rc)return ls_failed(LS_PROG_IO,rc);
    rc=st_read(at,&check,n);
    if(rc)return ls_failed(LS_VERIFY_READ,rc);
    if(memcmp(data,&check,n))return ls_failed(LS_MISMATCH,0);
    return 1;
}
// Ordinary resume entries remain 16 bytes. A manual save or a bank switch
// with existing slots writes one 256-byte page. Only publish the snapshot
// after verifying the complete page, including its trailing CRC.
static int ls_append(uint32_t mode,uint32_t seed,const LS_Book *save){
    if(!ls_store.enabled)return 0;
    ls_store.error=0;
    int b=ls_store.bank;
    for(int attempt=0;attempt<2;attempt++,b=1-b){
        int full=save||(ls_store.book.mask&&b!=ls_store.bookBank);
        int i=ls_store.next[b];
        if(full)i=(i+15)&~15;
        if(ls_store.foreign[b]||i+(full?LS_BOOK_ROWS:1)>LS_DATA_ROWS)continue;
        if(attempt&&!i&&ls_store.last.mode){
            // A reset before verification cannot leave data in the spare.
            // Older firmware may already have filled both reserved rows.
            int src=ls_store.bank;
            int row=ls_store.next[src]<LS_DATA_ROWS?LS_DATA_ROWS:ls_store.next[src];
            if(row<LS_SLOTS){
                // The seed field holds the expected first word of the new bank.
                LS_Record mark={LS_ROTATE_TAG|b,full?LS_BOOK_TAG:mode,ls_store.last.serial,0};
                mark.crc=st_crc32(&mark,12);
                if(!ls_program(ls_address(src,row),&mark,sizeof mark))return 0;
                ls_store.next[src]=row+1;
            }
        }
        uint32_t at=ls_address(b,i),n=full?LS_PAGE_BYTES:16u;
        LS_Record r={mode,seed,ls_store.last.serial+1u,0};
        LS_Page data;
        if(full){
            LS_BookPage *p=&data.page;
            p->tag=LS_BOOK_TAG;p->mode=mode;p->seed=seed;p->serial=r.serial;
            p->book=save?*save:ls_store.book;
            memset(p->reserved,0,sizeof p->reserved);
            p->crc=st_crc32(p,sizeof *p-4u);
        }else{
            r.crc=st_crc32(&r,12);data.row[0]=r;
        }
        if(!ls_program(at,&data,n))return 0;
        if(full){
            ls_store.book=data.page.book;ls_store.bookSerial=r.serial;ls_store.bookBank=b;
        }
        ls_store.next[b]=i+(full?LS_BOOK_ROWS:1);
        ls_store.last=r;ls_store.bank=b;
        return 1;
    }
    ls_store.error=ls_store.foreign[0]||ls_store.foreign[1]?LS_FOREIGN:LS_FULL;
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
        int rc=ls_erase_resume(ls_address(spare,0));
        if(rc){ls_failed(LS_ERASE_IO,rc);return;}
        ls_store.next[spare]=0;
    }
    if(mode!=ls_store.last.mode||seed!=ls_store.last.seed)ls_append(mode,seed,0);
}

// Only the physical SAVE/REC confirmation calls this. Leave the latest book
// intact until the other sector is blank and can accept a verified record.
static int ls_blank_sector(int bank){
    if((unsigned)bank>=2)return ls_failed(LS_BAD_RANGE,0);
    uint32_t at=ls_address(bank,0);
    int rc=ls_erase_resume(at);
    if(rc)return ls_failed(LS_ERASE_IO,rc);
    uint32_t words[64];
    for(uint32_t i=0;i<LS_SECTOR;i+=sizeof words){
        rc=st_read(at+i,words,sizeof words);
        if(rc)return ls_failed(LS_VERIFY_READ,rc);
        for(unsigned j=0;j<64;j++)if(words[j]!=0xffffffffu)return ls_failed(LS_NOT_BLANK,0);
    }
    return 1;
}
static inline int ls_reset_journal(void){
    ls_scan();
    if(!ls_store.enabled)return 0;
    int keep=ls_store.book.mask?ls_store.bookBank:ls_store.bank;
    int test=1-keep;
    // Program only an empty-space probe, never a valid startup record.
    // A power cut can leave a foreign page; a new confirmation can retry it.
    const uint32_t marker[4]={0x52455354u,0,0,0};
    ls_store.enabled=0;
    if(!ls_blank_sector(test)||
       !ls_program(ls_address(test,0),marker,sizeof marker)||
       !ls_blank_sector(test)||!ls_blank_sector(keep))return 0;
    ls_scan();
    if(!ls_store.enabled)return 0;
    if(ls_store.next[0]||ls_store.next[1])return ls_failed(LS_RESCAN,0);
    return 1;
}
