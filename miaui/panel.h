// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#include "strip.h"
static uint16_t frame[480][640];
enum { JADE=0x0948, LINE=0x224b, PAPER=0xffdb, PALE=0xaeb6, GOLD=0xfe0d };

static void band(int y,int h,uint16_t color){
    for(int j=y;j<y+h;j++)for(int x=480;x<640;x++)frame[j][x]=color;
}
static void label(int x,int y,const char *s,uint16_t color){
    while(*s){
        unsigned c=(uint8_t)*s++;
        if(c>=224){
            c=((c&15)<<12)|((s[0]&63)<<6)|(s[1]&63);
            s+=2;
        }
        unsigned i=0;
        while(i<sizeof codes/sizeof *codes&&codes[i]!=c)i++;
        if(i==sizeof codes/sizeof *codes)continue;
        for(int j=0;j<24;j++)for(int k=0;k<24&&x+k<640;k++){
            int a=glyphs[i][j*24+k];
            if(a)frame[y+j][x+k]=ls_blend(frame[y+j][x+k],color,a);
        }
        x+=widths[i];
    }
}
static void hint(int line,const char *keycap,const char *action,int active){
    int y=78+line*35;
    if(active)band(y-5,34,GOLD);
    label(490,y,keycap,active?JADE:GOLD);
    label(541,y,action,active?JADE:PAPER);
}
#define LOCAL(zh,en) (v->english?(en):(zh))
static void panel(void){
    LS_View *v=&ls.v;
    if(view!=LISTEN)idle_frames=0;
    uint16_t *pixels=display();
    for(int y=0;y<240;y++){
        for(int x=0;x<240;x++)frame[2*y][2*x]=frame[2*y][2*x+1]=*pixels++;
        memcpy(frame[2*y+1],frame[2*y],960);
    }
    band(0,480,JADE);
    band(58,2,LINE);band(428,2,LINE);
    const char *titles[]={"流觞","跟弹","编曲","收藏","菜单","分享"};
    const char *groups[]={"编曲","音量","乐器","空间"};
    const char *titles_en[]={"Listen","Live","Arrange","Saves","Menu","Share"};
    const char *groups_en[]={"Arrange","Levels","Voices","Space"};
    label(490,18,view==EDIT?LOCAL(groups,groups_en)[group]:LOCAL(titles,titles_en)[view],PAPER);
    label(580,18,LOCAL(v->play?"播放":"暂停",v->play?"Play":"Pause"),GOLD);
#if defined(PORTMASTER) || defined(ONION) || defined(GARLIC2)
    const char *footer=LOCAL("长按SELECT","Hold SELECT");
#else
    const char *footer=LOCAL("MENU  菜单","MENU  Options");
#endif
    char value[20];
    if(view==LISTEN){
        hint(0,"A",v->play?LOCAL("暂停","Pause"):LOCAL("播放","Play"),0);
        hint(1,"←→",LOCAL("选曲","Theme"),0);
        hint(2,"↑↓",LOCAL("速度","Tempo"),0);
        hint(3,"L/R",LOCAL("织体","Texture"),0);
        hint(4,"L2",LOCAL("环境","Ambience"),0);
        hint(5,"R2",LOCAL("拂弦","Strum"),held[R2]);
        hint(6,"X",LOCAL("再演绎","New take"),0);
        hint(7,"Y",LOCAL("编曲","Arrange"),0);
        hint(8,"B",LOCAL("跟弹","Live keys"),0);
        label(490,393,LOCAL("SELECT 收藏","SELECT  Saves"),PAPER);
    }else if(view==LIVE){
        static const char *caps[]={"←","↓","↑","→","Y","X","A","R2"};
        for(int i=0;i<8;i++){
            int pitch=ls_white_pitch(v,4+i);
            snprintf(value,sizeof value,"%c%d","CCDDEFFGGAAB"[pitch%12],pitch/12-1);
            hint(i,caps[i],value,held[keys[i]]);
        }
        hint(8,"L/R",LOCAL("八度","Octave"),0);hint(9,"L2",LOCAL("拂弦","Strum"),held[L2]);
        footer=LOCAL("B  返回","B  Back");
    }else if(view==EDIT){
        const char *knobs_en[]={"Faith","Dens","Var","Orn"};
        const char *spaces_en[]={"Verb","Size","Echo","Shim"};
        for(int i=0;i<4;i++){
            if(group==0||group==3){
                int n=group==0?v->now.knob[i]:ls_fx_position(&v->now,i);
                snprintf(value,sizeof value,"%d",n);
                hint(i,group?LOCAL(ls_spaces,spaces_en)[i]:LOCAL(ls_labels,knobs_en)[i],group&&!v->now.fx[i]?LOCAL("自动","Auto"):value,row==i);
            }else{
                char track[4];
                snprintf(track,sizeof track,"T%d",i+1);
                snprintf(value,sizeof value,"%d",v->now.level[i]);
                hint(i,track,v->now.muted>>i&1?LOCAL("静音","Mute"):i>=v->now.parts?LOCAL("预选","Preset"):
                    group==1?value:LOCAL("参与","On"),row==i);
            }
        }
        if(group==2)label(490,224,ls_part_name(&v->now,row,v->english),GOLD);
        hint(5,"←→",LOCAL("调整","Adjust"),0);
        hint(6,"L/R",LOCAL("换页","Page"),0);hint(7,"↑↓",LOCAL("选择","Select"),0);
        hint(8,"A",LOCAL("静音","Mute"),0);hint(9,"X",LOCAL("合奏","Reset"),0);
        footer=LOCAL("B  返回","B  Back");
    }else if(view==BOOK){
        hint(0,"←→",LOCAL("选位","Slot"),0);hint(1,"A",v->confirm?LOCAL("确认覆盖","Replace"):LOCAL("存入","Save"),0);
        if(ls_occupied(v)){
            hint(2,"A",LOCAL("长按读取","Hold: load"),0);
            hint(3,"Y",LOCAL("分享","Share"),0);
        }
        footer=LOCAL("B  返回","B  Back");
    }else if(view==OPTIONS){
        snprintf(value,sizeof value,LOCAL("%d 声部","%d voices"),v->now.parts);
        const char *items[]={LOCAL(ls_modes,ls_modes_en)[v->playback],value,
            LOCAL(v->now.answer?"应答开":"应答关",v->now.answer?"Reply on":"Reply off"),
            LOCAL("English","中文"),LOCAL("二维码","QR code"),LOCAL("退出到系统","Exit to OS")};
        for(int i=0;i<6;i++){
            hint(i,i==row?"→":"","",i==row);
            label(520,78+i*35,items[i],i==row?JADE:PAPER);
        }
        hint(8,"↑↓",LOCAL("选择","Select"),0);hint(9,"A",LOCAL("确认","OK"),0);
        footer=LOCAL("B  返回","B  Back");
    }else{
        label(490,90,LOCAL("扫码打开","Scan to open"),PAPER);
        label(490,128,LOCAL("这次演绎","this take"),PAPER);
        footer=LOCAL("B  返回","B  Back");
    }
    label(490,444,storage_error?LOCAL("仅本次有效","Save error"):footer,storage_error?GOLD:PALE);
}
#undef LOCAL
