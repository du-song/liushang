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
static const char *const ls_titles[]={"曲水流觞","梅花三弄","渔樵问答","平沙落雁","良宵引","箕山秋月","秋塞吟","流水","酒狂","潇湘水云","广陵散","普庵咒","阳关三叠","阳春白雪","夕阳箫鼓","神人畅"};
static const char *const ls_modes[]={"单曲循环","主题漫游","下一主题"};
static const char *const ls_modes_en[]={"Repeat","Roam","Next theme"};
static const char *const ls_styles[]={"弦歌","长吟","击节"};
static const char *const ls_spaces[]={"混响","大小","回声","泛音"};
static const char *const ls_spaces_en[]={"Space","Size","Echo","Shim"};
static const char *const ls_labels[]={"守意","疏密","变化","技法"};
static const char *const ls_instruments[LS_VOICES]={
    [0]="古筝",[1]="二胡",[2]="竹笛",[4]="古琴",[5]="琵琶",[6]="阮",
    [10]="箜篌",[11]="扬琴",[12]="编钟",[15]="中胡",[18]="洞箫",[20]="埙",
    [22]="笙",[27]="大鼓",[29]="木鱼",[33]="低音热瓦普",[35]="低音笙",
    [39]="马头琴",[41]="芦笙",[42]="堂鼓",[52]="口弦",[53]="呼麦"
};
static const char *const ls_titles_en[]={
    "Drifting Cups","Three Blooms","Oar & Axe","Geese Alight","Night Prelude",
    "Autumn Moon","Border Lament","Flowing Water","Drunken Revelry","River Mist",
    "Hidden Blade","Temple Chant","Westward","Spring Snow","River at Dusk","Sacred Dance"
};
static const char *const ls_styles_en[]={"Cantabile","Drone","Pulse"};
static const char *const ls_labels_en[]={"Fidelity","Density","Variation","Ornament"};
static const char *const ls_stages_en[]={"Intro","Theme","Var.","Climax","Return"};
static const char *const ls_amb_en[]={"Off","Rain","Spring","Bamboo"};
static const char *const ls_instruments_en[LS_VOICES]={
    [0]="Guzheng",[1]="Erhu",[2]="Dizi",[4]="Guqin",[5]="Pipa",[6]="Ruan",
    [10]="Konghou",[11]="Yangqin",[12]="Bells",[15]="Zhonghu",[18]="Xiao",[20]="Xun",
    [22]="Sheng",[27]="Dagu",[29]="Muyu",[33]="Bass Rawap",[35]="Bass Sheng",
    [39]="Matouqin",[41]="Lusheng",[42]="Tanggu",[52]="Kouxian",[53]="Khoomei"
};
static const char *ls_part_name(const LS_Take *c,int t,int en){
    // Read only the frame snapshot. The ISR can change the take between stripes.
    const uint8_t *patch=c->patch;
    if(t<2&&patch[0]==6&&patch[1]==6)
        return en?(t?"Ruan II":"Ruan I"):(t?"伴阮":"主阮");
    const char *s=(en?ls_instruments_en:ls_instruments)[patch[t]];
    return s?s:"-";
}
static const char *const ls_stages[]={"引子","呈示","变奏","高潮","回归"};
static const char *const ls_volume_zh[]={"低","中","高"};
static const char *const ls_volume_en[]={"Low","Mid","High"};
static const char *const ls_amb[]={"无","雨声","泉水","竹林"};
static const uint8_t ls_colors[]={0,1,0,3,3,1,2,0,2,3,3,3,2,0,3,0};
_Static_assert(sizeof ls_titles/sizeof *ls_titles==LS_TITLES &&
               sizeof ls_titles_en/sizeof *ls_titles_en==LS_TITLES &&
               (int)INK_TITLES==LS_TITLES,"each title needs two names and a landscape");
_Static_assert(sizeof ls_colors/sizeof *ls_colors==sizeof ls_titles/sizeof *ls_titles,
               "each title needs a control palette");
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
// The short English labels share a baseline and use proportional advances.
// A positive span centers a label. A negative span aligns its right edge.
static void ls_latin_text(int x,int y,int span,const char *s,const LS_Glyph *font,uint16_t color){
    int height=font==ls_title_font?24:16;
    if(y>=ls_top+16||y+height<=ls_top)return;
    int width=0;
    for(const char *q=s;*q;q++)width+=font[*q-32].width;
    if(span>0)x+=(span-width)/2;
    if(span<0)x-=width;
    for(;*s;s++){
        LS_Glyph g=font[*s-32];
        for(int i=0;i<g.width;i++,x++){
            if((unsigned)x>=240)continue;
            const uint8_t *column=ls_latin+g.offset+i*(height/4);
            for(int j=0;j<height;j++){
                if(y+j<ls_top||y+j>=ls_top+16)continue;
                int a=column[j/4]>>(2*(j%4))&3;
                if(!a)continue;
                uint16_t *dst=ls_px+(y+j-ls_top)*240+x;
                *dst=a==3?color:ls_blend(*dst,color,a==1?8:24);
            }
        }
    }
}
static void ls_caption(int x,int y,int en,const char *zh,const char *latin,uint16_t color){
    if(en)ls_latin_text(x,y,0,latin,ls_body,color);
    else ls_text(x,y,zh,LS_SMALL,color);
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
        // Freeze the landscape of the shared take, even in the slot browser.
        const uint8_t *bytes=v->shared.bytes;
        int scene=LS_TITLES*5+bytes[LS_TITLE_OFFSET]; // separate from all five live chapters
        uint32_t seed=ls_get32(bytes+LS_SEED_OFFSET);
        if(ls_cached_scene!=scene||last_seed!=seed){
            ink_draw(bytes[LS_TITLE_OFFSET],0,seed);
            ls_cached_scene=scene;
            last_seed=seed;
        }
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
    ls_clean=!uboot&&(v->homeArt||v->page==L_ART||v->page==L_HELP||
             (idle&&v->play&&v->page==L_NORMAL&&!v->toast&&!v->listening&&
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
    ls_caption(5,196,v->english,"乐器","Inst",level?dim:amber);
    ls_caption(5,220,v->english,"音量","Vol",level?amber:dim);
    for(int i=0;i<4;i++){
        // The second chair can display the five-character bass name.
        static const uint8_t centers[4]={61,114,167,215};
        int x=centers[i],live=i<c->parts&&!(c->muted>>i&1);
        int adjusting=v->toast&&v->msg==L_KNOB&&i==v->selected;
        uint16_t base=live?paper:i<c->parts?0x8451:p[1];
        uint16_t name=level?(live?dim:base):adjusting?amber:base;
        const char *s=ls_part_name(c,i,v->english);
        if(v->english){
            if(c->patch[i]==33)s="B.Rawap";
            if(c->patch[i]==35)s="B.Sheng";
            ls_latin_text(x-24,192,48,s,ls_narrow,name);
        }else{
            int count=0;
            for(const char *q=s;*q;q++)if((*q&0xc0)!=0x80)count++;
            int compact=count>3;
            ls_text(x-count*(compact?11:15)/2,compact?195:193,s,compact?LS_COMPACT:LS_SMALL,name);
        }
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

// A 240px quick guide. Keep each button's short and long actions adjacent.
// The bottom two rows follow the physical keyboard from left to right.
static void ls_help(int en){
    // Button legends are language-independent. Three dots mean hold.
    static const char *const buttons[][2]={
        {"PLAY","GLO"},{"PRESETS","EDIT"},{"SELECT","EDIT x2"},
        {"ALGO","ENV"},{"SEQ","MASTER"},
        {"REC","FX"},{"REC...","FX..."},{"SAVE","LFO/..."},
        {"SAVE...","SCL"},{"ARP","HOME..."}
    };
    static const char *const names[][4]={
        {"播停","编曲","Play/pause","Arrange"},
        {"换曲","音量","Piece","Levels"},
        {"速度","乐器","Tempo","Instrument"},
        {"织体","声部","Style","Parts"},
        {"续播","总音量","Mode","Volume"},
        {"再演绎","空间","New take","Space"},
        {"上一版","恢复","Previous","Reset"},
        {"存入","环境/量","Save","Amb/vol"},
        {"读取","应答","Load","Reply"},
        {"二维码","ENG","QR code","中文"}
    };
    _Static_assert(sizeof buttons/sizeof *buttons==sizeof names/sizeof *names,"guide");
    const uint16_t ink=0x0925,light=0xffdb,key=0xf569,rule=0x334b;
    ls_box(0,0,240,240,ink);
    for(int i=0;i<2;i++){
        ls_box(120,5+96*i,1,87,rule);
        ls_box(6,96+96*i,228,1,rule);
    }
    const LS_Glyph *font=en?ls_narrow:ls_body;
    for(int j=0;j<10;j++){
        int y=5+j*18+(j>=5?6:0);
        if(y>=ls_top+16||y+16<=ls_top)continue;
        for(int side=0;side<2;side++){
            int x=side*120,label=x+(en?59:67);
            ls_latin_text(x+6,y,0,buttons[j][side],font,key);
            const char *name=names[j][2*en+side];
            if((uint8_t)*name<128)ls_latin_text(label,y,0,name,font,light);
            else ls_text(label,y,name,LS_SMALL,light);
        }
    }
    static const char *const piano[][6]={
        {"白键","跟弹","OCT","八度","黑1-5","选段"},
        {"黑6-9","静音","10","合奏","11","拂弦"},
        {"White","Play","OCT","Octave","Black 1-5","Jump"},
        {"Black 6-9","Mute","10","All","11","Strum"}
    };
    const int stop[]={5,50,87,118,158,205};
    for(int j=0;j<2;j++)for(int i=0;i<6;i++){
        const char *s=piano[2*en+j][i];
        int y=199+18*j,color=(i&1)?light:key;
        if(en)ls_latin_text(stop[i],y,0,s,ls_narrow,color);
        else ls_text(stop[i],y,s,LS_SMALL,color);
    }
}
// An ivory sheet reserved for the QR matrix, with four clear modules on each side.
static void ls_share_card(const LS_View *v,int top,uint16_t *buf){
    enum { scale=4, origin=(240-QR_N*scale)/2, margin=origin-4*scale };
    const int id=v->shared.bytes[LS_TITLE_OFFSET],en=v->english;
    const uint16_t sheet=0xffdc,ink=0x0925;
    for(int y=top;y<top+16;y++){
        uint16_t *row=buf+(y-top)*240;
        for(int x=0;x<240;x++)row[x]=sheet;
        // Fade all four edges to paper, with a lighter wash behind the title.
        int dy=y<120?y:239-y;
        int wash=dy<margin?(margin-1-dy)*(y<120?14:28)/(margin-1):0;
        for(int edge=0;edge<(wash?120:margin);edge++){
            int side=edge<margin?(margin-1-edge)*28/(margin-1):0;
            int alpha=((32-side)*(32-wash)+16)/32;
            int left=paper[y*240+edge],right=paper[y*240+239-edge];
            row[edge]=left>=221&&left<=223?ink_table[left]:ls_blend(ink_table[left],sheet,alpha);
            row[239-edge]=ls_blend(ink_table[right],sheet,alpha);
        }
        if(y>=origin&&y<240-origin){
            const uint8_t *code=qr_cell[(y-origin)/scale];
            for(int i=0;i<QR_N;i++)if(code[i]&1)
                for(int k=0;k<scale;k++)row[origin+i*scale+k]=ink;
        }
    }
    if(en)ls_latin_text(0,7,240,ls_titles_en[id],ls_title_font,ink);
    else{
        const char *name=ls_titles[id];
        int n=0;
        while(name[n])n++;
        ls_text((240-24*(n/3))/2,6,name,LS_LARGE,ink);
    }
}

static void ls_draw(const LS_View *v,const LS_Take *choice,int top,uint16_t *buf,int uboot){
    const LS_Take *c=&v->now;
    const uint16_t *p=washes[ls_colors[c->id]];
    const uint16_t ink=p[4],light=p[0],orange=0xfd08,dim=0xa5d5;
    const uint16_t style=c->id>=14?0xd6fb:dim;
    int en=v->english;
    ls_top=top;ls_px=buf;
    if(v->page==L_SHARE&&!uboot){
        ls_share_card(v,top,buf);
        return;
    }
    if(v->page==L_HELP&&!uboot){ls_help(en);return;}
    int border=top<48||top>=192;
    if(v->opening&&!uboot&&(!border||!ls_open_ui)){
        for(int i=0;i<16*240;i++)buf[i]=ls_open_palette[paper[top*240+i]];
        return;
    }
    if(!border||ls_reveal==6){
        for(int i=0;i<16*240;i++)buf[i]=ink_table[paper[top*240+i]];
        if(ls_clean&&ls_reveal==6){
            if(v->languageTime&&v->page==L_ART){
                ls_box(78,104,84,31,ink);
                if(en)ls_latin_text(78,111,84,"English",ls_body,light);
                else ls_text(105,111,"中文",0,light);
            }
            return;
        }
    }else for(int i=0;i<16*240;i++)buf[i]=ink;
    if(top<48&&en){
        ls_latin_text(8,11,0,ls_titles_en[c->id],ls_title_font,light);
        ls_latin_text(232,6,-1,ls_styles_en[c->palette],ls_body,style);
        ls_number(200,25,c->bpm,light);
        ls_latin_text(232,25,-1,"BPM",ls_body,light);
    }else if(top<48){
        ls_text(8,11,ls_titles[c->id],1,light);
        ls_text(123,16,ls_styles[c->palette],0,style);
        ls_number(197,16,c->bpm,light);
        ls_text(206,16,"BPM",0,light);
    }
    if(top>=192&&(v->page==L_MIX||v->page==L_PATCH)){
        ls_mixer(v,p);
    }else if(top>=192){
        for(int i=0;i<5;i++){
            int x=10+45*i,here=v->chapter==i;
            uint16_t fg=here?orange:v->queuedBar==ls_cut[i]?0xffff:dim;
            if(en)ls_latin_text(x,193,39,ls_stages_en[i],ls_narrow,fg);
            else ls_text(x+4,193,ls_stages[i],0,fg);
            ls_box(x,211,39,2,p[3]);
            int n=(ls_cut[i+1]-ls_cut[i])*v->length;
            if(i<=v->chapter)ls_box(x,210,here&&!v->done?2+37*((v->bar-ls_cut[i])*v->length+v->step)/n:39,3,here?orange:dim);
        }
        for(int i=0;i<4;i++){
            int x=4+59*i,n=c->knob[i],sp=v->page==L_SPACE;
            if(sp){
                n=ls_fx_position(c,i);
                if(!c->fx[i])ls_box(x+3,223,3,3,orange);
            }
            uint16_t fg=v->toast&&v->msg==L_KNOB&&v->selected==i?orange:light;
            if(en)ls_latin_text(x,216,54,sp?ls_spaces_en[i]:ls_labels_en[i],ls_narrow,fg);
            else ls_text(x+12,216,sp?ls_spaces[i]:ls_labels[i],LS_SMALL,fg);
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
        if(v->reset>=LS_ASK){
            ls_caption(16,60,en,"清空全部收藏","Clear all 8 slots?",orange);
            ls_caption(16,85,en,"并重置启动记忆","Reset startup memory",light);
            ls_caption(16,108,en,"清空后无法撤销","Cannot be undone",light);
            ls_caption(16,134,en,"按住 REC 两秒","Hold REC for 2 s",orange);
            ls_box(16,155,208,3,p[3]);
            if(v->reset>=LS_HOLD)ls_box(16,155,208*v->resetTime/LS_MS(2000),3,orange);
            ls_caption(16,164,en,"其他按键取消","Other keys cancel",dim);
            return;
        }
#ifdef LS_MIAUI
        ls_text(16,57,"A SAVE",0,light);
        ls_text(155,57,"B 退出",0,dim);
#else
        ls_caption(16,57,en,"SAVE","SAVE",light);
        if(!v->play)ls_caption(71,57,en,"REC 清空","REC Reset",dim);
        ls_caption(155,57,en,"OCT 选位","OCT Select",dim);
#endif
        for(int i=0;i<LS_PLACES;i++){
            int x=15+27*i,active=v->pick==i+1,used=v->slots>>i&1;
            uint16_t col=active?ink:used?light:dim;
            if(active)ls_box(x,79,21,24,orange);
            ls_number(x+15,81,i+1,col);
            if(used)ls_box(x+7,99,7,2,col);
        }
        if(filled){
            if(en)ls_latin_text(16,115,0,ls_titles_en[choice->id],ls_body,light);
            else ls_text(16,110,ls_titles[choice->id],1,light);
            ls_code(155,116,choice->seed,dim);
            ls_caption(16,139,en,ls_styles[choice->palette],ls_styles_en[choice->palette],dim);
            ls_number(173,139,choice->bpm,light);ls_text(185,139,"BPM",0,dim);
        }else{
            ls_caption(16,113,en,"空位","Empty slot",orange);
            ls_caption(16,139,en,ls_titles[c->id],ls_titles_en[c->id],light);
            ls_code(155,139,c->seed,dim);
        }
        ls_box(16,160,208,1,p[3]);
        ls_caption(16,166,en,v->confirm?"再按覆盖":filled?"短按覆盖":"短按存入",
                   v->confirm?"Tap to confirm":filled?"Tap to replace":"Tap to save",orange);
#ifdef LS_MIAUI
        if(filled)ls_text(132,166,"长按读取",0,light);
#else
        ls_caption(132,166,en,filled?"长按读取":"HOME 退出",filled?"Hold to load":"HOME  Exit",light);
#endif
        if(v->saveTime&&filled)
            ls_box(132,184,60*v->saveTime/LS_MS(700),2,orange);
    }else if(uboot||v->queuedId>=0||v->queuedBar>=0||v->listening||v->reply||
            (v->toast&&v->msg!=L_KNOB&&v->msg!=L_TEMPO)){
        const char *a="",*b="";
        int number=-1;
        if(uboot){a="UBOOT";number=uboot;}
        else if(v->queuedId>=0){a=(en?"Next":"下句");b=(en?ls_titles_en:ls_titles)[v->queuedId];}
        else if(v->queuedBar>=0){a=(en?"Next":"下句");b=(en?ls_stages_en:ls_stages)[ls_section(v->queuedBar)];}
        else if(v->listening)a=(en?"Listening":"聆听");
        else if(v->reply)a=(en?"Reply":"应答");
        else switch(v->msg){
        case L_FX_RESET:a=(en?"Space restored":"恢复推荐空间");break;
        case L_AMB_LEVEL:a=en?"Ambience":"环境音量";b=(en?ls_volume_en:ls_volume_zh)[v->now.ambLevel];break;
        case L_AMB:a=(en?"Ambience":"环境");b=(en?ls_amb_en:ls_amb)[v->now.ambient];break;
        case L_RESPONSE:a=(en?"Reply":"应答");b=v->now.answer?(en?"On":"开"):(en?"Off":"关");break;
        case L_SIZE:a=(en?"Parts":"声部");number=c->parts;break;
        case L_LAST:a=v->msgValue?(en?"No previous take":"暂无上一版"):(en?"Previous take":"上一版");break;
        case L_SAVED:a=(en?"Saved":"已存入");number=v->msgValue;break;
        case L_CLEARED:a=(en?"Storage reset":"已清空并重置");break;
        case L_RESET_ERR:a=(en?"Reset failed":"重置失败");number=v->msgValue;break;
        case L_TEMP:a=(en?"Session only":"仅本次有效");number=v->msgValue;break;
        case L_RECALL:a=(en?"Loaded":"已取回");number=v->msgValue;break;
        case L_FLOW:a=(en?ls_modes_en:ls_modes)[v->playback];break;
        case L_OCT:a=(en?"Octave":"八度");b=v->oct<0?"-1":v->oct?"+1":"0";break;
        case L_NEW:a=(en?"New take":"再演绎");break;
        case L_CASCADE:a=(en?"Strum":"拂弦");break;
        case L_MUTED:
            if(v->msgValue==4)a=(en?"All parts":"恢复合奏");
            else{a=ls_part_name(c,v->msgValue,en);b=c->muted>>v->msgValue&1?(en?"Muted":"静音"):(en?"On":"恢复");}
            break;
        }
        if(en){
            ls_box(26,83,188,31,ink);
            ls_latin_text(38,90,0,a,ls_body,light);
            ls_latin_text(202,90,-1,b,ls_body,orange);
            if(number>=0)ls_number(202,90,number,orange);
            return;
        }
        ls_box(38,83,164,31,ink);
        int x=ls_text(53,90,a,0,light);
        ls_text(x+13,90,b,0,orange);
        if(number>=0)ls_number(177,90,number,orange);
    }
}
