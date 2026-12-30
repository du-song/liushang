// SPDX-License-Identifier: AGPL-3.0-only
// In-memory FM-1 only. Exercise the exact OTA and loader cores against
// the offline installer's packets, without USB or access to a physical device.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define FELUCCA_OTA_DRYRUN 0
#define FELUCCA_ID "FM-1_76830007"
#include "bsp/chip/ota.c"
#include "loader/ldr_core.c"

static uint8_t memory[1<<20], expected[LDR_APP_HI], buffer[OTA_FRAME_MAX];
static int committed,requests;
static int ota_wire_send(const uint8_t *p,uint32_t n){
    assert(fwrite(p,1,n,stdout)==n);
    fflush(stdout);
    requests++;
    return 0;
}
static int ota_frame_get(const uint8_t **p,uint32_t *n){
    assert(getchar()==0xf0);
    *n=0;
    for(;;){
        int c=getchar();
        if(c==0xf7)break;
        assert(c>=0&&c<128&&*n<sizeof(buffer));
        buffer[(*n)++]=c;
    }
    *p=buffer;
    return 1;
}
static void ota_frame_done(void){}
static uint32_t ota_now_ms(void){static uint32_t ms;return ++ms;}
static void ota_idle(void){}
static void ota_show(uint32_t step,int32_t code){assert(step<9&&code==0);}
static void ota_commit(const uint8_t *p){assert(!memcmp(p,memory+OTA_RES,80));committed=1;}
static int read_model(uint32_t off,void *p,uint32_t n){
    assert(off<=sizeof memory&&n<=sizeof memory-off);
    memcpy(p,memory+off,n);
    return 0;
}
static int write_model(uint32_t off,const uint8_t *p,uint32_t n){
    assert(off<=sizeof memory&&n<=sizeof memory-off);
    for(uint32_t i=0;i<n;i++){
        assert((p[i]&memory[off+i])==p[i]);
        memory[off+i]=p[i];
    }
    return 0;
}
static int ota_fread(uint32_t off,void *p,uint32_t n){return read_model(off,p,n);}
static int ldr_fread(uint32_t off,void *p,uint32_t n){return read_model(off,p,n);}
static int ota_erase(uint32_t off){
    assert(off>=OTA_AREA&&off<OTA_AREA+OTA_AREA_LEN&&!(off&4095));
    memset(memory+off,0xff,4096);
    return 0;
}
static int ldr_erase(uint32_t off){
    assert(committed||off==(OTA_RES&~4095u));
    if(off==(OTA_RES&~4095u))return ota_erase(off);
    assert(off>=LDR_APP_LO&&off<LDR_APP_HI&&!(off&4095));
    memset(memory+off,0xff,4096);
    return 0;
}
static int ota_prog(uint32_t off,const void *p,uint32_t n){
    assert(off>=OTA_AREA&&off+n<=OTA_AREA+OTA_AREA_LEN);
    return write_model(off,p,n);
}
static int ldr_prog(uint32_t off,const void *p,uint32_t n){
    assert(committed&&off>=LDR_APP_LO&&off+n<=LDR_APP_HI);
    return write_model(off,p,n);
}
static void ldr_record_clear(void){committed=0;}
static void ldr_progress(uint32_t done,uint32_t total){assert(done<=total);}
int main(void){
    FILE *f=fopen(".build/expected-test-image","rb");
    assert(f&&fread(expected,1,sizeof expected,f)==sizeof expected&&fgetc(f)==EOF);
    fclose(f);
    memset(memory,0xa5,sizeof memory);
    memcpy(memory,expected,LDR_APP_LO);  // SDK boot area of the test fixture
    assert(ota_session()==0&&committed);
    ota_deadline=0; // Restart into loader.
    assert(ldr_session()==0&&!committed);
    assert(!memcmp(memory,expected,sizeof expected));
    assert(ota_boot_cleanup()>=0);
    for(size_t i=LDR_APP_HI;i<sizeof memory;i++)
        assert(memory[i]==(i>=OTA_AREA&&i<OTA_AREA+OTA_AREA_LEN?0xff:0xa5));
    fprintf(stderr,"In-memory FM-1: %d requests, full image verified, boot and user areas intact\n",requests);
    return 0;
}
