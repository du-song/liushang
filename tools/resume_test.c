// SPDX-License-Identifier: AGPL-3.0-only
// Simulate only the two banks assigned to Liushang. Reject writes outside
// them, interrupted programs, and attempts to flip NOR bits back to one.
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "bsp/chip/fm1_flash_policy.h"
#include "src/storage.c"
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
    assert(n==16&&!(off&15));writes++;
    uint8_t *dst=region(off,n);
    for(int j=0;j<limit;j++){assert(dst[j]==255);dst[j]=((const uint8_t *)p)[j];}
    return limit<16?-1:0;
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
    uint32_t first=ls_mode(0,0,1),next=ls_mode(13,2,0);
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
    flash_ok=0;ls_scan();assert(!ls_store.last.mode&&!ls_store.enabled);
    flash_ok=1;memset(nor,42,sizeof nor);ls_scan();before=writes+erases;
    record(first,77,1);assert(writes+erases==before);
    puts("Resume: reboot, rollback, 16 interrupted writes, rotation, foreign data OK");
}
