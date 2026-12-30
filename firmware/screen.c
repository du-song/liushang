// SPDX-License-Identifier: AGPL-3.0-only
// 240 x 240 RGB565. Render 16 scan lines at a time into the existing SPI canvas.
#include "scenery.c"
#include "qr.h"
// Paper, inactive, muted, track and ink colors in RGB565.
static const uint16_t washes[][5]={
    {0xffdb, 0x3bcd, 0x3bad, 0x336c, 0x1166},
    {0xff7b, 0x7310, 0x6aef, 0x62cf, 0x20e6},
    {0xffbb, 0x82a8, 0x7a67, 0x7a47, 0x30e4},
    {0xefbd, 0x4391, 0x4351, 0x3b30, 0x1147}
};
#include "font.h"
static const char *const ls_titles[]={"曲水流觞","梅花三弄","渔樵问答","平沙落雁","良宵引","箕山秋月","秋塞吟","流水","酒狂","潇湘水云","广陵散","普庵咒","阳关三叠","阳春白雪"};
static const char *const ls_styles[]={"弦歌","长吟","击节"};
static const char *const ls_labels[]={"守意","疏密","变化","技法"};
static const char *const ls_instruments[54]={
    [0]="古筝",[1]="二胡",[2]="竹笛",[4]="古琴",[5]="琵琶",[6]="阮",
    [10]="箜篌",[11]="扬琴",[12]="编钟",[15]="中胡",[18]="洞箫",[20]="埙",
    [22]="笙",[27]="大鼓",[29]="木鱼",[33]="低音热瓦普",[35]="低音笙",
    [39]="马头琴",[41]="芦笙",[42]="堂鼓",[52]="口弦",[53]="呼麦"
};
static const char *ls_part_name(const LS_Take *c,int t){
    // Read only the frame snapshot. The ISR can change the take between stripes.
    const uint8_t *patch=c->patch;
    if(t<2&&patch[0]==6&&patch[1]==6)return t?"伴阮":"主阮";
    const char *s=ls_instruments[patch[t]];
    return s?s:"-";
}
static const char *const ls_stages[]={"引子","呈示","变奏","高潮","回归"};
static const char *const ls_amb[]={"无","雨声","泉水","竹林"};
static const int ls_colors[]={0,1,0,3,3,1,2,0,2,3,3,3,2,0};
static uint16_t *ls_px;
static int ls_top;
static void ls_box(int x,int y,int w,int h,uint16_t color){
    int bottom=ls_bound(y+h,ls_top,ls_top+16);
    int right=ls_bound(x+w,0,240);
    for(int j=y<ls_top?ls_top:y;j<bottom;j++)
        for(int i=x<0?0:x;i<right;i++)ls_px[(j-ls_top)*240+i]=color;
}
enum { LS_SMALL, LS_LARGE, LS_COMPACT };
static int ls_char(int x,int y,int ch,int face,uint16_t c){
    int s=face==LS_LARGE?24:face==LS_COMPACT?12:16;
    int width=face==LS_LARGE?24:face==LS_COMPACT?11:ch<128?9:15;
    if(y>=ls_top+16||y+s<=ls_top||ch==32)return width;
    const uint16_t *chars=face==LS_LARGE?ls_large_chars:face==LS_COMPACT?ls_compact_chars:ls_small_chars;
    int lo=0,hi=(face==LS_LARGE?sizeof ls_large_chars:face==LS_COMPACT?sizeof ls_compact_chars:sizeof ls_small_chars)/sizeof *chars-1;
    while(lo<hi){int m=(lo+hi)/2;if(chars[m]<ch)lo=m+1;else hi=m;}
    if(chars[lo]!=ch)return width;
    const uint8_t *pix=face==LS_LARGE?ls_large[lo]:face==LS_COMPACT?ls_compact[lo]:ls_small[lo];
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
static int ls_text(int x,int y,const char *s,int face,uint16_t c){
    while(*s){
        int ch=(uint8_t)*s++;
        if(ch>=224){
            ch=(ch&15)<<12;
            ch|=(*s++&63)<<6; ch|=(*s++&63);
        }
        x+=ls_char(x,y,ch,face,c);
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
// Smoothstep in RGB565's 32 blend steps. The seal keeps its own three pigments.
static unsigned ls_fade(uint32_t time,uint32_t begin,uint32_t end){
    if(time<=begin)return 0;
    if(time>=end)return 32;
    unsigned t=(time-begin)*64/(end-begin);
    return (t*t*(192-2*t)+4096)>>13;
}
static uint16_t ls_open_palette[256];
static unsigned ls_open_ui;
static int ls_cached_scene=-1;
static void ls_picture(const LS_View *v,int uboot,int idle,uint32_t tick){
    static uint32_t last_seed,previous;
    if(v->page==L_SHARE&&!uboot){
        qr_prepare(&v->shared);
        ls_art_visible=0;
        previous=tick;
        return;
    }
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
    if(v->opening&&!uboot){
        unsigned a=ls_fade(v->opening,LS_MS(LS_SEAL_MS),LS_MS(LS_ART_MS));
        for(unsigned i=0;i<256;i++)ls_open_palette[i]=
            i>=221&&i<=223?ink_table[i]:ls_blend(0,ink_table[i],a);
        ls_open_ui=ls_fade(v->opening,LS_MS(LS_ART_MS),LS_MS(LS_OPEN_MS));
    }
    ls_clean=!uboot&&(v->page==L_ART||v->page==L_HELP||
             (idle&&v->play&&v->page==L_NORMAL&&!v->toast&&!v->thin&&!v->listening&&
              !v->reply&&v->queuedId<0&&v->queuedBar<0));
    if(first)ls_reveal=ls_clean?6:0;
    else if(elapsed){
        int step=elapsed>6?(v->page==L_ART?6:1):(int)elapsed;
        ls_reveal=ls_bound(ls_reveal+(ls_clean?step:-2*step),0,6);
    }
    ls_art_visible=ls_clean&&ls_reveal==6&&v->page==L_NORMAL;
}
// Both rows remain visible. The gold edge follows the function of K1-K4.
static void ls_mixer(const LS_View *v,const uint16_t *p){
    const LS_Take *c=&v->now;
    int level=v->page==L_MIX,active=level?216:192;
    uint16_t amber=0xfd08,paper=p[0],dim=0xb617;
    ls_box(0,active,240,24,ls_blend(p[4],paper,4));
    ls_box(0,active+2,3,20,amber);
    ls_text(6,196,"乐器",0,level?dim:amber);
    ls_text(6,220,"音量",0,level?amber:dim);
    for(int i=0;i<4;i++){
        // The second chair can display the five-character bass name.
        static const uint8_t centers[4]={61,114,167,215};
        int x=centers[i],live=i<c->parts&&!(c->muted>>i&1);
        int adjusting=v->toast&&v->msg==L_KNOB&&i==v->selected;
        uint16_t base=live?paper:i<c->parts?0x8451:p[1];
        uint16_t name=level?(live?dim:base):adjusting?amber:base;
        const char *s=ls_part_name(c,i);
        int count=0;
        for(const char *q=s;*q;q++)if((*q&0xc0)!=0x80)count++;
        int compact=count>3;
        ls_text(x-count*(compact?11:15)/2,compact?195:193,s,compact?LS_COMPACT:LS_SMALL,name);
        int size=ls_options(c,i)->count,at=ls_option_index(c,i);
        for(int j=0;j<size;j++){
            int here=j==at;
            ls_box(x+6*j-3*(size-1)-(here?2:1),here?210:211,here?4:2,here?4:2,
                   here?name:p[1]);
        }
        int n=c->level[i],width=n==127?42:n?ls_bound((42*n+63)/127,1,41):0;
        ls_box(x-21,226,42,4,p[3]);
        ls_box(x-21,226,width,4,level?(adjusting?amber:base):live?dim:base);
    }
}

// One 240px page. Group transport and playing controls in two short columns.
static void ls_help(void){
    static const char *const rows[][4]={
        {"PLAY","播停","GLO","编曲"},
        {"PRESETS","换曲","EDIT","音量"},
        {"SELECT","速度","再按","乐器"},
        {"ALGO","织体","ENV","声部"},
        {"REC","再演绎","FX","环境"},
        {"长按REC","上一版","按住LFO","独奏"},
        {"SAVE","存取","SCL","应答"},
        {"ARP","二维码","OCT","八度"},
        {"SEQ","漫游","MASTER","总音量"},
        {"白键","跟弹","黑1-5","选段"}
    };
    const uint16_t ink=0x0925,light=0xffdb,key=0xf569,rule=0x334b;
    ls_box(0,0,240,240,ink);
    ls_box(0,0,240,26,0x11e8);ls_box(0,4,3,18,0xe309);
    ls_text(8,5,"操作速查",0,light);ls_text(157,5,"HOME 全画",0,light);
    ls_box(120,31,1,161,rule);
    ls_box(8,196,224,1,rule);
    for(int j=0;j<10;j++){
        int y=30+j*18+(j==9?9:0);
        if(y>=ls_top+16||y+16<=ls_top)continue;
        ls_text(6,y,rows[j][0],0,key);ls_text(72,y,rows[j][1],0,light);
        ls_text(127,y,rows[j][2],0,key);ls_text(192,y,rows[j][3],0,light);
    }
    ls_text(6,219,"黑6-9",0,key);ls_text(53,219,"静音",0,light);
    ls_text(96,219,"10",0,key);ls_text(118,219,"合奏",0,light);
    ls_text(168,219,"11",0,key);ls_text(190,219,"拂弦",0,light);
}
static void ls_draw(const LS_View *v,const LS_Take *choice,int top,uint16_t *buf,int uboot){
    const LS_Take *c=&v->now;
    const uint16_t *p=washes[ls_colors[c->id]];
    const uint16_t ink=p[4],light=p[0],orange=0xfd08,dim=0xa5d5;
    ls_top=top;ls_px=buf;
    if(v->page==L_SHARE&&!uboot){
        // 37 modules at five physical pixels, plus 27/28 white pixels.
        // Leave the quiet zone untouched, including at the corners.
        for(int i=0;i<16*240;i++)buf[i]=0xffff;
        for(int y=top;y<top+16;y++){
            if(y<27||y>=27+QR_N*5)continue;
            const uint8_t *row=qr_cell[(y-27)/5];
            for(int x=0;x<QR_N;x++)if(row[x]&1){
                uint16_t *p=buf+(y-top)*240+27+x*5;
                for(int j=0;j<5;j++)p[j]=0;
            }
        }
        return;
    }
    if(v->page==L_HELP&&!uboot){ls_help();return;}
    int border=top<48||top>=192;
    if(v->opening&&!uboot&&(!border||!ls_open_ui)){
        for(int i=0;i<16*240;i++)buf[i]=ls_open_palette[paper[top*240+i]];
        return;
    }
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
    if(top>=192&&(v->page==L_MIX||v->page==L_PATCH)){
        ls_mixer(v,p);
    }else if(top>=192){
        for(int i=0;i<5;i++){
            int x=10+45*i,here=v->chapter==i;
            uint16_t fg=here?orange:v->queuedBar==ls_cut[i]?0xffff:dim;
            ls_text(x+4,193,ls_stages[i],0,fg);
            ls_box(x,211,39,2,p[3]);
            int n=(ls_cut[i+1]-ls_cut[i])*v->length;
            if(i<=v->chapter)ls_box(x,210,here&&!v->done?2+37*((v->bar-ls_cut[i])*v->length+v->step)/n:39,3,here?orange:dim);
        }
        for(int i=0;i<4;i++){
            int x=4+59*i,n=c->knob[i];
            uint16_t fg=v->toast&&v->msg==L_KNOB&&v->selected==i?orange:light;
            ls_text(x+12,216,ls_labels[i],LS_SMALL,fg);
            int width=n==100?52:n?ls_bound((52*n+50)/100,1,51):0;
            ls_box(x+1,234,52,3,p[3]);ls_box(x+1,234,width,3,fg);
        }
    }
    if(border){
        unsigned a=v->opening&&!uboot?32-ls_open_ui:ls_alpha[ls_reveal];
        if(a)for(int i=0;i<16*240;i++)
            buf[i]=ls_blend(buf[i],ink_table[paper[top*240+i]],a);
        return;
    }
    if(v->page==L_ART&&!uboot)return;
    if(v->page==L_BOOK&&!uboot){
        int filled=ls_occupied(v);
        ls_box(6,51,228,138,ink);
        ls_text(16,57,"SAVE 收藏",0,light);
        ls_text(125,57,"OCT -/+ 选位",0,dim);
        for(int i=0;i<LS_PLACES;i++){
            int x=15+27*i,active=v->pick==i+1,used=v->slots>>i&1;
            uint16_t col=active?ink:used?light:dim;
            if(active)ls_box(x,79,21,24,orange);
            ls_number(x+15,81,i+1,col);
            if(used)ls_box(x+7,99,7,2,col);
        }
        if(filled){
            ls_text(16,110,ls_titles[choice->id],1,light);
            ls_code(155,116,choice->seed,dim);
            ls_text(16,139,ls_styles[choice->palette],0,dim);
            ls_text(65,139,choice->flow?"漫游":"整曲",0,dim);
            ls_number(173,139,choice->bpm,light);ls_text(185,139,"BPM",0,dim);
        }else{
            ls_text(16,113,"空位",0,orange);
            ls_text(16,139,ls_titles[c->id],0,light);
            ls_code(155,139,c->seed,dim);
        }
        ls_box(16,160,208,1,p[3]);
        ls_text(16,166,v->confirm?"再按覆盖":filled?"短按覆盖":"短按存入",0,orange);
        ls_text(132,166,filled?"长按读取":"HOME 退出",0,light);
        if(v->saveTime&&filled)
            ls_box(132,184,60*v->saveTime/LS_MS(700),2,orange);
    }else if(uboot||v->thin||v->queuedId>=0||v->queuedBar>=0||v->listening||v->reply||
            (v->toast&&v->msg!=L_KNOB&&v->msg!=L_TEMPO)){
        const char *a="",*b="";
        int number=-1;
        if(uboot){a="UBOOT";number=uboot;}
        else if(v->thin)a="留白";
        else if(v->queuedId>=0){a="下句";b=ls_titles[v->queuedId];}
        else if(v->queuedBar>=0){a="下句";b=ls_stages[ls_section(v->queuedBar)];}
        else if(v->listening)a="聆听";
        else if(v->reply)a="应答";
        else switch(v->msg){
        case L_AMB:a="环境";b=ls_amb[v->now.ambient];break;
        case L_RESPONSE:a="应答";b=v->now.answer?"开":"关";break;
        case L_SIZE:a="声部";number=c->parts;break;
        case L_LAST:a=v->msgValue?"暂无上一版":"上一版";break;
        case L_SAVED:a="已存入";number=v->msgValue;break;
        case L_TEMP:a="仅本次有效";break;
        case L_RECALL:a="已取回";number=v->msgValue;break;
        case L_FLOW:a=v->now.flow?"漫游":"整曲";break;
        case L_END:a="曲终";break;
        case L_OCT:a="八度";b=v->oct<0?"-1":v->oct?"+1":"0";break;
        case L_NEW:a="再演绎";break;
        case L_CASCADE:a="拂弦";break;
        case L_MUTED:
            if(v->msgValue==4)a="恢复合奏";
            else{a=ls_part_name(c,v->msgValue);b=c->muted>>v->msgValue&1?"静音":"恢复";}
            break;
        }
        ls_box(38,83,164,31,ink);
        int x=ls_text(53,90,a,0,light);
        ls_text(x+13,90,b,0,orange);
        if(number>=0)ls_number(177,90,number,orange);
    }
}
