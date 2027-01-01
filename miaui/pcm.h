// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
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
