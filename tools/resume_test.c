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
static int flash_ok=1,writes,erases,limit=16,cut_bank=-1,failErase,failRead,badWrite,skipErase,failProg;
static uint8_t nor[8192];
static uint8_t *region(uint32_t at,uint32_t n){
    assert(FL_IN(at,n,0xfa000u,0xfc000u));
    return nor+(at-0xfa000u);
}
static int st_read(uint32_t off,void *p,uint32_t n){
    if(failRead&&!--failRead)return -1;
    memcpy(p,region(off,n),n);return 0;
}
static int st_erase(uint32_t off){
    assert((off&4095)==0);erases++;
    if(failErase&&!--failErase)return -1;
    if(skipErase)return 0;
    memset(region(off,4096),255,4096);return 0;
}
static int st_prog(uint32_t off,const void *p,uint32_t n){
    assert((n==16||n==256)&&!(off&(n-1)));writes++;
    if(failProg)return FL_ERR_BUFFER;
    uint8_t *dst=region(off,n);
    int count=cut_bank<0||cut_bank==(int)((off-0xfa000u)/4096)?limit:(int)n;
    for(int j=0;j<count&&j<(int)n;j++){assert(dst[j]==255);dst[j]=((const uint8_t *)p)[j];}
    if(badWrite)dst[0]^=1;
    return count<(int)n?-1:0;
}
#define fl_write(off,p,n) (assert((const void *)(p)==(const void *)&ls_tx),st_prog(off,p,n))
#define ls_erase_resume st_erase
#include "../firmware/resume.c"
static void record(uint32_t mode,uint32_t seed,int quiet){
    ls_remember(mode,seed,quiet,0);
    ls_remember(mode,seed,quiet,600);
}
// Cut every first program in a fresh bank, reboot, then prove a later
// resume AND manual save survive. An existing book makes rotation copy it.
static void rotation_cuts(uint32_t mode){
    LS_Book old={.mask=1},newer={.mask=3};
    uint8_t filled[sizeof nor];
    for(int copy=0;copy<2;copy++){
        limit=256;
        memset(nor,255,sizeof nor);ls_scan();
        if(copy)assert(ls_append(mode,0,&old));
        while(ls_store.next[0]<LS_DATA_ROWS)
            assert(ls_append(mode,1,NULL));
        memcpy(filled,nor,sizeof nor);
        for(int page=copy;page<2;page++){
            for(int cut=0;cut<(page?256:16);cut++){
                memcpy(nor,filled,sizeof nor);ls_scan();
                cut_bank=1;limit=cut;
                assert(!ls_append(mode,2,page&&!copy?&newer:NULL));
                cut_bank=-1;limit=256;ls_scan();
                assert(ls_store.last.seed==1&&ls_store.book.mask==(unsigned)copy);
                int before=erases;
                record(mode,3,0);
                assert(erases==before);
                record(mode,3,1);
                ls_scan();assert(ls_store.last.seed==3&&ls_store.book.mask==(unsigned)copy);
                assert(ls_append(mode,4,&newer));ls_scan();
                assert(ls_store.last.seed==4&&ls_store.book.mask==3);
            }
        }
        // A torn intent must never authorize an erase. Retry after reboot.
        for(int cut=0;cut<16;cut++){
            memcpy(nor,filled,sizeof nor);ls_scan();
            limit=cut;
            assert(!ls_append(mode,2,NULL));
            limit=256;ls_scan();
            assert(ls_store.last.seed==1&&!ls_store.next[1]);
            assert(ls_append(mode,3,NULL));ls_scan();
            assert(ls_store.last.seed==3&&ls_store.book.mask==(unsigned)copy);
        }
        // An intent alone must not authorize erasing unrelated data.
        memcpy(nor,filled,sizeof nor);ls_scan();
        cut_bank=1;limit=0;
        assert(!ls_append(mode,2,NULL));
        cut_bank=-1;limit=256;
        nor[4096]=0;ls_scan();
        assert(ls_store.foreign[1]);
        // No ownership proof for arbitrary data in the spare.
        memcpy(nor,filled,sizeof nor);nor[4096]=0;ls_scan();
        int before=erases;
        record(mode,5,1);
        assert(ls_store.foreign[1]&&erases==before&&nor[4096]==0);
    }
}
int main(void){
    (void)st_load;(void)st_save;
    uint32_t first=ls_mode(0,0,1,0),next=ls_mode(13,2,0,1);
    assert(first==0x4c530140u && next==0x4c53032du && ls_valid_mode(next));
    assert(!ls_valid_mode(next^0x100u));
    assert(LS_BOOK_TAG!=LS_OLD_BOOK_TAG&&LS_OLD_BOOK_TAG==0x4c534201u);
    for(unsigned id=0;id<256;id++)for(unsigned pal=0;pal<16;pal++){
        uint32_t mode=ls_mode(id,pal,LS_ROAM,1);
        assert(ls_mode_palette(mode)==pal&&ls_mode_title(mode)==id);
        assert(ls_valid_mode(mode)==(pal<LS_TEXTURES));
    }
    assert(!ls_mode(0,16,0,0));
    assert(!ls_valid_mode(LS_BOOK_TAG)&&!ls_valid_mode(LS_ROTATE_TAG));
    assert(!ls_valid_mode(first|0x4000u)&&!ls_valid_mode(first|0x8000u));
    assert(!ls_valid_mode(ls_mode(256,0,0,0))&&!ls_valid_mode(ls_mode(-1,0,0,0)));
    for(unsigned id=0;id<256;id++)for(unsigned pal=0;pal<3;pal++)
    for(unsigned p=0;p<LS_PLAYBACK_COUNT;p++)for(int en=0;en<2;en++){
        uint32_t mode=ls_mode(id,pal,p,en);
        assert(ls_valid_mode(mode)&&ls_mode_title(mode)==id&&ls_mode_palette(mode)==pal);
        assert(ls_playback(mode)==p&&!!(mode&LS_ENGLISH)==en);
        if(id<16)assert(mode==(LS_FORMAT|id|(pal<<4)|(p<<6)|((unsigned)en<<9)));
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
        uint32_t mode=ls_mode(j%256,j%3,(j/3)%3,j%2);
        record(mode,j,1);ls_scan();
        assert(ls_store.last.seed==j&&ls_store.last.mode==mode);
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
    // A failure before the final erase leaves the last verified book readable.
    memcpy(backup,nor,sizeof nor);
    for(int k=0;k<20;k++){
        memcpy(nor,backup,sizeof nor);
        limit=k<16?k:256;
        failErase=k>=16&&k<19?k-15:0;
        badWrite=k==19;
        assert(!ls_reset_journal());
        assert(ls_store.error==(k<16?41:k<19?31:LS_MISMATCH));
        ls_scan();
        assert(!memcmp(&ls_store.book,&saved,sizeof saved));
    }
    badWrite=0;
    memcpy(nor,backup,sizeof nor);
    skipErase=1;assert(!ls_reset_journal()&&ls_store.error==LS_NOT_BLANK);skipErase=0;
    failRead=33; // 32 pages before blank verification
    assert(!ls_reset_journal()&&ls_store.error==51);
    failProg=1;assert(!ls_reset_journal()&&ls_store.error==46);failProg=0;
    ls_scan();assert(!memcmp(&ls_store.book,&saved,sizeof saved));
    before=writes+erases;
    failRead=1;assert(!ls_reset_journal()&&ls_store.error==21);assert(writes+erases==before);
    flash_ok=0;assert(!ls_reset_journal()&&ls_store.error==LS_NO_FLASH);assert(writes+erases==before);ls_scan();assert(!ls_store.last.mode&&!ls_store.enabled);
    flash_ok=1;memset(nor,42,sizeof nor);ls_scan();before=writes+erases;
    record(first,77,1);assert(!ls_append(next,88,&saved));assert(writes+erases==before);
    assert(ls_store.foreign[0]&&ls_store.foreign[1]&&ls_store.error==LS_FOREIGN);
    assert(ls_reset_journal());
    for(unsigned i=0;i<sizeof nor;i++)assert(nor[i]==255);
    ls_scan();assert(ls_store.enabled&&!ls_store.last.mode&&!ls_store.book.mask);
    assert(ls_append(first,91,&saved));ls_scan();
    assert(ls_store.last.seed==91&&!memcmp(&ls_store.book,&saved,sizeof saved));
    assert(ls_reset_journal());ls_scan();
    assert(!ls_store.last.mode&&!ls_store.book.mask);
    assert(!ls_store.error);
    // Upgrade a fully occupied 22-byte book. Neither the old page nor its
    // contents are rewritten by boot. A later save uses all 28 bytes.
    memset(nor,255,sizeof nor);
    LS_OldPage prior={.tag=LS_OLD_BOOK_TAG,.mode=first,.seed=247,.serial=8,.mask=255};
    for(int i=0;i<8;i++)for(int j=0;j<22;j++)prior.slot[i][j]=i*22+j;
    prior.crc=st_crc32(&prior,sizeof prior-4u);
    memcpy(nor,&prior,sizeof prior);ls_scan();
    assert(ls_store.last.seed==247&&ls_store.book.mask==255);
    for(int i=0;i<8;i++){
        assert(!memcmp(prior.slot[i],ls_store.book.slot[i].bytes,22));
        for(int j=22;j<28;j++)assert(!ls_store.book.slot[i].bytes[j]);
    }
    LS_Book migrated=ls_store.book;
    migrated.slot[7].bytes[27]=0xa5;
    int savedWrites=writes;
    assert(ls_append(next,248,&migrated));ls_scan();
    assert(!memcmp(nor,&prior,sizeof prior)&&!memcmp(&ls_store.book,&migrated,sizeof migrated));
    assert(writes==savedWrites+1&&ls_store.next[0]==32);
    LS_WidePage wide={.tag=LS_WIDE_BOOK_TAG,.mode=first,.seed=121,.serial=10,.mask=255};
    for(int i=0;i<8;i++)memcpy(wide.slot[i],migrated.slot[i].bytes,28);
    wide.crc=st_crc32(&wide,sizeof wide-4u);
    memcpy(nor+512,&wide,sizeof wide);ls_scan();
    assert(ls_store.next[0]==50&&ls_store.last.seed==121&&!memcmp(&ls_store.book,&migrated,sizeof migrated));
    assert(ls_append(next,123,NULL));ls_scan();
    assert(ls_store.last.seed==123&&ls_store.next[0]==51);
    assert(ls_append(first,199,&migrated));ls_scan();
    assert(ls_store.last.seed==199&&ls_store.next[0]==80);
    rotation_cuts(first);
    rotation_cuts(ls_mode(255,2,LS_NEXT_TITLE,1));
    puts("Resume: reboot, rollback, interrupted records, manual slots, rotation cuts and retries, foreign data OK");
}
