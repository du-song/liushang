// SPDX-License-Identifier: AGPL-3.0-only
// 240 x 240 RGB565. Render 16 scan lines at a time into the existing SPI canvas.
#include "scenery.c"
// Paper, inactive, muted, track and ink colors in RGB565.
static const uint16_t washes[][5]={
    {0xffdb, 0x3bcd, 0x3bad, 0x336c, 0x1166},
    {0xff7b, 0x7310, 0x6aef, 0x62cf, 0x20e6},
    {0xffbb, 0x82a8, 0x7a67, 0x7a47, 0x30e4},
    {0xefbd, 0x4391, 0x4351, 0x3b30, 0x1147}
};
#include "font.h"
static const char *const ls_titles[]={"曲水流觞","梅花三弄","渔樵问答","平沙落雁","良宵引","箕山秋月","秋塞吟","流水","酒狂","潇湘水云","广陵散"};
static const char *const ls_styles[]={"丝竹","长音","击节"};
static const char *const ls_labels[]={"守意","疏密","变化","技法"};
static const char *const ls_stages[]={"引子","呈示","变奏","高潮","回归"};
static const char *const ls_amb[]={"无","雨声","泉水","竹林"};
static const int ls_colors[]={0,1,0,3,3,1,2,0,2,3,3};
static uint16_t *ls_px;
static int ls_top;
static void ls_box(int x,int y,int w,int h,uint16_t color){
    int bottom=ls_bound(y+h,ls_top,ls_top+16);
    int right=ls_bound(x+w,0,240);
    for(int j=y<ls_top?ls_top:y;j<bottom;j++)
        for(int i=x<0?0:x;i<right;i++)ls_px[(j-ls_top)*240+i]=color;
}
static int ls_char(int x,int y,int ch,int big,uint16_t c){
    int lo=0,hi=sizeof ls_chars/sizeof ls_chars[0]-1;
    int width=big?24:ch<128?9:15;
    if(y>=ls_top+16||y+width+7<=ls_top||ch==32)return width;
    while(lo<hi){int m=(lo+hi)/2;if(ls_chars[m]<ch)lo=m+1;else hi=m;}
    int s=big?24:16;
    const uint8_t *pix=big?ls_large[lo]:ls_small[lo];
    if(ls_chars[lo]!=ch)return width;
    for(int j=0;j<s;j++){
        if(y+j<ls_top||y+j>=ls_top+16)continue;
        for(int i=0;i<width&&x+i<240;i++){
            int n=j*s+i,alpha=(pix[n/4]>>(2*(n%4)))&3;
            if(!alpha||x+i<0)continue;
            uint16_t *at=ls_px+(y+j-ls_top)*240+x+i;
            if(alpha==3)*at=c;
            else {
                uint32_t a=alpha==1?1:3;
                *at=(((((*at&0xf81f)*(4-a)+(c&0xf81f)*a)>>2)&0xf81f)|
                     ((((*at&0x07e0)*(4-a)+(c&0x07e0)*a)>>2)&0x07e0));
            }
        }
    }
    return width;
}
static int ls_text(int x,int y,const char *s,int big,uint16_t c){
    while(*s){
        int ch=(uint8_t)*s++;
        if(ch>=224){
            ch=(ch&15)<<12;
            ch|=(*s++&63)<<6; ch|=(*s++&63);
        }
        x+=ls_char(x,y,ch,big,c);
    }
    return x;
}
static void ls_number(int right,int y,int n,uint16_t c){
    do{ls_char(right-=9,y,'0'+n%10,0,c);n/=10;}while(n);
}
static void ls_code(int x,int y,uint32_t seed,uint16_t color){
    for(int i=6;i>=0;i--){
        ls_char(x+9*i,y,"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[seed%36],0,color); seed/=36;
    }
}
// The picture is anchored at (0,0) in both views. Only the two 48-row
// control strips dissolve. Keep a reversible envelope on the display clock.
static int ls_clean,ls_reveal;
static const uint8_t ls_alpha[]={0,2,8,16,24,30,32};
static uint16_t ls_blend(uint16_t ui,uint16_t art,unsigned a){
    unsigned b=32-a;
    return ((((ui&0xf81fu)*b+(art&0xf81fu)*a+0x8010u)>>5)&0xf81fu)|
           ((((ui&0x07e0u)*b+(art&0x07e0u)*a+0x0200u)>>5)&0x07e0u);
}
static int ls_cached_scene=-1;
static void ls_picture(const LS_View *v,int uboot,int idle,uint32_t tick){
    static uint32_t last_seed,previous;
    int first=ls_cached_scene<0;
    unsigned elapsed=tick-previous;
    previous=tick;
    int scene=v->now.id*5+v->chapter;
    if(ls_cached_scene!=scene || last_seed!=v->now.seed){
        ink_draw(v->now.id,v->chapter,v->now.seed);
        ls_cached_scene=scene;
        last_seed=v->now.seed;
    }
    ink_motion(tick);
    ls_clean=idle && v->play && !v->page && !v->toast && !v->thin && !v->listening &&
             !v->reply && !uboot && v->queuedId<0 && v->queuedBar<0;
    if(first)ls_reveal=ls_clean?6:0;
    else if(elapsed){
        int step=elapsed>6?1:(int)elapsed;
        ls_reveal=ls_bound(ls_reveal+(ls_clean?step:-2*step),0,6);
    }
}
static void ls_draw(const LS_View *v,const LS_Take *choice,int top,uint16_t *buf,int uboot){
    const LS_Take *c=&v->now;
    const uint16_t *p=washes[ls_colors[c->id]];
    const uint16_t ink=p[4],light=p[0],orange=0xfd08,dim=0xa5d5;
    ls_top=top;ls_px=buf;
    int border=top<48||top>=192;
    if(!border||ls_reveal==6){
        for(int i=0;i<16*240;i++)buf[i]=ink_table[paper[top*240+i]];
        if(ls_clean&&ls_reveal==6)return;
    }else for(int i=0;i<16*240;i++)buf[i]=ink;
    if(top<48){
        ls_text(8,11,ls_titles[c->id],1,light);
        ls_text(123,16,ls_styles[c->palette],0,dim);
        ls_number(197,16,c->bpm,light);
        ls_text(206,16,"BPM",0,light);
    }
    if(top>=192){
        for(int i=0;i<5;i++){
            int x=10+45*i,here=v->chapter==i;
            uint16_t fg=here?orange:v->queuedBar==ls_cut[i]?0xffff:dim;
            ls_text(x+4,193,ls_stages[i],0,fg);
            ls_box(x,211,39,2,p[3]);
            int n=(ls_cut[i+1]-ls_cut[i])*v->length;
            if(i<=v->chapter)ls_box(x,210,here&&!v->done?2+37*((v->bar-ls_cut[i])*v->length+v->step)/n:39,3,here?orange:dim);
        }
        for(int i=0;i<4;i++){
            int x=4+59*i,mix=v->page==L_MIX,active=!mix||(i<c->parts&&!(c->muted>>i&1));
            uint16_t fg=active?light:p[1];
            if(!mix)ls_text(x,216,ls_labels[i],0,dim);
            else{ls_text(x,216,"声",0,dim);ls_number(x+25,216,i+1,dim);}
            int n=mix?c->level[i]:c->knob[i];
            if(v->toast&&v->msg==L_VERSION&&v->selected==i)fg=orange;
            ls_number(x+56,216,n,fg);
            ls_box(x+1,234,52,2,p[3]);ls_box(x+1,234,52*n/(mix?127:100),2,fg);
        }
    }
    if(border){
        if(ls_reveal)for(int i=0;i<16*240;i++)
            buf[i]=ls_blend(buf[i],ink_table[paper[top*240+i]],ls_alpha[ls_reveal]);
        return;
    }
    if(v->page==L_BOOK&&!uboot){
        ls_box(9,57,222,94,ink);ls_box(9,57,3,94,orange);
        ls_text(22,65,v->pick?"取回收藏":"收藏当前版本",0,orange);
        ls_number(195,65,v->pick,dim);ls_text(197,65,"/",0,dim);ls_number(216,65,v->slots,dim);
        ls_text(22,90,ls_titles[choice->id],1,light);ls_code(149,95,choice->seed,light);
        ls_text(22,124,"SELECT 选曲  SAVE 确认",0,light);
    }else if(uboot||v->thin||v->queuedId>=0||v->queuedBar>=0||v->listening||v->reply||
            (v->toast&&v->msg!=L_VERSION&&v->msg!=L_TEMPO)){
        const char *a="",*b="";
        int number=-1;
        if(uboot){a="UBOOT";number=uboot;}
        else if(v->thin)a="留白";
        else if(v->queuedId>=0){a="下句";b=ls_titles[v->queuedId];}
        else if(v->queuedBar>=0){a="下句";b=ls_stages[ls_section(v->queuedBar)];}
        else if(v->listening)a="聆听";
        else if(v->reply)a="应答";
        else switch(v->msg){
        case L_AMB:a="环境";b=ls_amb[v->ambient];break;
        case L_RESPONSE:a="应答";b=v->answer?"开":"关";break;
        case L_SIZE:a="声部";number=c->parts;break;
        case L_LAST:a=v->msgValue?"暂无上一版":"上一版";break;
        case L_SAVED:a="已收藏";number=v->slots;break;
        case L_RECALL:a="已取回";number=v->msgValue;break;
        case L_PHRASE:a=v->loop?"本句循环":"继续行进";break;
        case L_FLOW:a=v->flow?"漫游":"整曲";break;
        case L_END:a="曲终";break;
        case L_OCT:a="八度";b=v->oct<0?"-1":v->oct?"+1":"0";break;
        case L_CANCEL:a="已取消";break;
        case L_NEW:a="重新演绎";break;
        case L_CASCADE:a="飞瀑";break;
        case L_MUTED:a="声部";break;
        }
        ls_box(38,83,164,31,ink);
        int x=ls_text(53,90,a,0,light);
        ls_text(x+13,90,b,0,orange);
        if(number>=0)ls_number(177,90,number,orange);
        if(v->msg==L_MUTED&&x==83&&!b[0]&&!v->thin&&!v->listening&&!v->reply)
            for(int i=0;i<c->parts;i++)ls_number(117+i*21,90,i+1,c->muted>>i&1?p[2]:orange);
    }
}
