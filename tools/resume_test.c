// SPDX-License-Identifier: AGPL-3.0-only
// Simulate only the two banks assigned to Liushang. Reject writes outside
// them, interrupted programs, and attempts to flip NOR bits back to one.
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "bsp/chip/fm1_flash_policy.h"
#ifdef __APPLE__
#define section(name) section("__DATA,__pool")
#endif
#include "src/storage.c"
#ifdef __APPLE__
#undef section
#endif
static int flash_ok=1,writes,erases,limit=16;
static uint8_t nor[8192];
static uint8_t *region(uint32_t at,uint32_t n){
    assert(FL_IN(at,n,0xfa000u,0xfc000u));
    return nor+(at-0xfa000u);
}
static int st_read(uint32_t off,void *p,uint32_t n){
    memcpy(p,region(off,n),n);return 0;
}
static int st_erase(uint32_t off){
    assert((off&4095)==0);erases++;
    memset(region(off,4096),255,4096);return 0;
}
static int st_prog(uint32_t off,const void *p,uint32_t n){
    assert((n==16||n==256)&&!(off&(n-1)));writes++;
    uint8_t *dst=region(off,n);
    for(int j=0;j<limit&&j<(int)n;j++){assert(dst[j]==255);dst[j]=((const uint8_t *)p)[j];}
    return limit<(int)n?-1:0;
}
#define fl_write st_prog
#define ls_erase_resume st_erase
#include "../firmware/resume.c"
static void record(uint32_t mode,uint32_t seed,int quiet){
    ls_remember(mode,seed,quiet,0);
    ls_remember(mode,seed,quiet,600);
}
int main(void){
    (void)st_load;(void)st_save;
    uint32_t first=ls_mode(0,0,1,0),next=ls_mode(13,2,0,1);
    assert(first==0x4c530140u && next==0x4c53032du && ls_valid_mode(next));
    assert(!ls_valid_mode(next^0x100u));
    assert(LS_BOOK_TAG==0x4c534201u);
    for(int p=0;p<LS_PLAYBACK_COUNT;p++)for(int en=0;en<2;en++){
        uint32_t mode=ls_mode(15,2,p,en);
        assert(ls_valid_mode(mode)&&ls_playback(mode)==(unsigned)p&&!!(mode&LS_ENGLISH)==en);
    }
    assert(!ls_valid_mode(ls_mode(0,0,LS_PLAYBACK_COUNT,0)));
    memset(nor,255,sizeof nor);ls_scan();assert(!ls_store.last.mode);
    ls_remember(first,194,1,0);ls_remember(next,0,1,500);
    ls_remember(next,0,1,1099);assert(!writes);
    ls_remember(next,0,1,1100);ls_scan();
    assert(ls_store.last.mode==next&&!ls_store.last.seed);
    record(next,0,0);assert(writes==1);
    for(int k=0;k<16;k++){
        limit=k;record(first,UINT32_MAX,0);ls_scan();
        assert(ls_store.last.mode==next&&!ls_store.last.seed);
    }
    limit=16;
    for(unsigned j=1;j<=1200;j++){
        record(first,j,1);ls_scan();
        assert(ls_store.last.seed==j&&ls_store.last.mode==first);
    }
    assert(erases==4);
    int before=erases;
    for(unsigned i=1201;i<=1499;i++)record(next,i,0);
    assert(erases==before);ls_scan();assert(ls_store.last.seed==1499);
    // When a newer record is corrupt, start at the last complete one.
    nor[ls_address(ls_store.bank,ls_store.next[ls_store.bank]-1)-LS_JOURNAL+12]^=1;
    ls_scan();assert(ls_store.last.seed==1498);
    record(first,UINT32_MAX,1);ls_scan();assert(ls_store.last.seed==UINT32_MAX);
    LS_Book saved={.mask=129},other={.mask=255};
    saved.slot[7].bytes[3]=0xabu;
    limit=256;
    assert(ls_append(first,0,&saved));
    record(next,48,1);ls_scan();
    assert(ls_store.last.seed==48&&!memcmp(&ls_store.book,&saved,sizeof saved));
    uint8_t backup[sizeof nor];memcpy(backup,nor,sizeof nor);
    for(limit=0;limit<256;limit++){
        memcpy(nor,backup,sizeof nor);ls_scan();
        assert(!ls_append(next,73,&other));ls_scan();
        assert(ls_store.last.seed==48&&!memcmp(&ls_store.book,&saved,sizeof saved));
    }
    for(unsigned i=0;i<60;i++){
        other.slot[6].bytes[3]=i;
        assert(ls_append(next,i,&other));ls_scan();
        record(next,i,1);
        assert(ls_store.last.seed==i&&!memcmp(&ls_store.book,&other,sizeof other));
    }
    for(unsigned i=60;i<800;i++){
        record(first,i,1);ls_scan();
        assert(ls_store.last.seed==i&&!memcmp(&ls_store.book,&other,sizeof other));
    }
    before=erases;
    while(ls_append(next,123,&saved)){}
    assert(erases==before);ls_scan();assert(ls_store.book.mask==129);
    record(next,123,1);assert(erases==before+1);
    assert(ls_append(first,124,&other));ls_scan();
    nor[ls_address(ls_store.bank,ls_store.next[ls_store.bank])-LS_JOURNAL-1]^=1;
    ls_scan();assert(ls_store.book.mask==129&&ls_store.last.seed==123);
    // A page with an unknown tag is never used for a save or a restart.
    memset(nor,255,sizeof nor);
    LS_BookPage unknown={.tag=0xdeadbeefu,.mode=first,.seed=97,.serial=1,.book=saved};
    unknown.crc=st_crc32(&unknown,sizeof unknown-4u);
    memcpy(nor,&unknown,sizeof unknown);ls_scan();
    assert(!ls_store.last.mode&&!ls_store.book.mask&&ls_store.foreign[0]);
    assert(ls_append(next,98,&saved));ls_scan();
    assert(ls_store.last.seed==98&&!memcmp(&ls_store.book,&saved,sizeof saved));
    flash_ok=0;ls_scan();assert(!ls_store.last.mode&&!ls_store.enabled);
    flash_ok=1;memset(nor,42,sizeof nor);ls_scan();before=writes+erases;
    record(first,77,1);assert(!ls_append(next,88,&saved));assert(writes+erases==before);
    puts("Resume: reboot, rollback, 272 interrupted writes, manual slots, rotation, foreign data OK");
}
