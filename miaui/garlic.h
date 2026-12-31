// SPDX-License-Identifier: AGPL-3.0-only
// Original RG35XX, GarlicOS 1.4.9. No SDL2 display driver or glibc required.
// Device measurements: github.com/alex-13021991/RG35XX-Development/tree/main/TechnicalProfile
// Linux 3.10 delivers the old 32-bit evdev timestamp even with 64-bit musl time_t.
typedef struct { uint32_t sec,usec; uint16_t type,code; int32_t value; } PadEvent;
_Static_assert(sizeof(PadEvent)==16,"32-bit kernel event");
static void garlic_event(PadEvent e,uint32_t now){
    if(e.type==EV_KEY&&e.value!=2){
        static const int map[]={A,B,-1,X,Y,-1,L1,R1,-1,-1,SELECT,START,MENU,VOL_UP,VOL_DOWN};
        unsigned index=e.code-BTN_GAMEPAD;
        if(index<sizeof map/sizeof *map)button(map[index],e.value,now);
    }else if(e.type==EV_ABS){
        if(e.code==ABS_HAT0X||e.code==ABS_HAT0Y){
            int neg=e.code==ABS_HAT0X?LEFT:UP;
            int pos=e.code==ABS_HAT0X?RIGHT:DOWN;
            button(neg,e.value<0,now);button(pos,e.value>0,now);
        }else if(e.code==ABS_Z||e.code==ABS_RZ)
            button(e.code==ABS_Z?L2:R2,e.value>127,now);
    }
}
static int find_pad(void){
    for(int n=0;n<16;n++){
        char path[40],name[128]={0};
        snprintf(path,sizeof path,"/dev/input/event%d",n);
        int fd=open(path,O_RDONLY|O_NONBLOCK);
        if(fd<0)continue;
        if(ioctl(fd,EVIOCGNAME(sizeof name-1),name)>=0&&strstr(name,"RG35XX"))return fd;
        close(fd);
    }
    return -1;
}
static int valid_screen(const struct fb_var_screeninfo *v,const struct fb_fix_screeninfo *f){
    return v->xres==640&&v->yres==480&&v->bits_per_pixel==16&&
        v->red.offset==11&&v->green.offset==5&&v->blue.offset==0&&
        !v->xoffset&&f->line_length==1280&&f->smem_len>=sizeof frame&&
        v->yoffset<=(f->smem_len-sizeof frame)/1280;
}
static void set_param(struct snd_pcm_hw_params *p,int key,unsigned value){
    struct snd_interval *i=&p->intervals[key-SNDRV_PCM_HW_PARAM_FIRST_INTERVAL];
    i->min=i->max=value;
    i->integer=1;
}
static int configure_audio(int fd){
    struct snd_pcm_hw_params p={0};
    p.rmask=~0u;
    p.masks[SNDRV_PCM_HW_PARAM_ACCESS].bits[0]=1u<<SNDRV_PCM_ACCESS_RW_INTERLEAVED;
    p.masks[SNDRV_PCM_HW_PARAM_FORMAT].bits[0]=1u<<SNDRV_PCM_FORMAT_S16_LE;
    p.masks[SNDRV_PCM_HW_PARAM_SUBFORMAT].bits[0]=1u<<SNDRV_PCM_SUBFORMAT_STD;
    for(unsigned i=0;i<sizeof p.intervals/sizeof *p.intervals;i++)p.intervals[i].max=~0u;
    set_param(&p,SNDRV_PCM_HW_PARAM_CHANNELS,2);
    set_param(&p,SNDRV_PCM_HW_PARAM_RATE,FS);
    set_param(&p,SNDRV_PCM_HW_PARAM_PERIOD_SIZE,512);
    set_param(&p,SNDRV_PCM_HW_PARAM_PERIODS,4);
    struct snd_pcm_sw_params sw={.period_step=1,.avail_min=512,.xfer_align=1,
        .start_threshold=1024,.stop_threshold=2048,.boundary=1u<<30};
    return ioctl(fd,SNDRV_PCM_IOCTL_HW_PARAMS,&p)>=0&&
        ioctl(fd,SNDRV_PCM_IOCTL_SW_PARAMS,&sw)>=0&&ioctl(fd,SNDRV_PCM_IOCTL_PREPARE)>=0;
}
static int play_block(int fd){
    int16_t samples[256];
    stereo_block(samples);
    unsigned pos=0,retries=0;
    while(pos<sizeof samples){
        ssize_t n=write(fd,(char *)samples+pos,sizeof samples-pos);
        if(n>0)pos+=n;
        else if(n<0&&errno==EINTR)continue;
        else if(n<0&&errno==EPIPE&&retries++<3&&ioctl(fd,SNDRV_PCM_IOCTL_PREPARE)>=0)continue;
        else return 0;
    }
    return 1;
}
#ifndef VARIANT_TEST
int main(void){
    int fb=open("/dev/fb0",O_RDWR);
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
    if(fb<0||ioctl(fb,FBIOGET_VSCREENINFO,&v)<0||ioctl(fb,FBIOGET_FSCREENINFO,&f)<0||
        !valid_screen(&v,&f)){fputs("Requires RG35XX 640x480 RGB565 display\n",stderr);return 1;}
    void *screen=mmap(NULL,f.smem_len,PROT_WRITE|PROT_READ,MAP_SHARED,fb,0);
    if(screen==MAP_FAILED){perror("fb0");return 1;}
    int pad=find_pad();
    if(pad<0){fputs("RG35XX Gamepad unavailable\n",stderr);return 1;}
    int audio=open("/dev/snd/pcmC0D0p",O_WRONLY);
    if(audio<0||!configure_audio(audio)){perror("ALSA");return 1;}
    resume_profile();
    uint32_t last=0;
    int result=1;
    while(!quitting){
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC,&ts);
        uint32_t now=(uint32_t)ts.tv_sec*1000u+ts.tv_nsec/1000000;
        PadEvent e;
        ssize_t n;
        while((n=read(pad,&e,sizeof e))==sizeof e)garlic_event(e,now);
        if(n>=0||(errno!=EAGAIN&&errno!=EINTR)){perror("Gamepad");break;}
        update_controls(now);
        if(!play_block(audio)){perror("PCM");break;}
        if(saved_revision!=ls.v.revision)save_profile();
        if(now-last>=50){
            last=now;panel();
            memcpy((char *)screen+v.yoffset*f.line_length,frame,sizeof frame);
        }
    }
    if(quitting){save_profile();result=0;}
    close(audio);close(pad);munmap(screen,f.smem_len);close(fb);
    return result;
}
#endif
