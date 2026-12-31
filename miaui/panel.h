// SPDX-License-Identifier: AGPL-3.0-only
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
        x+=c<128?14:22;
    }
}
static void hint(int line,const char *keycap,const char *action,int active){
    int y=78+line*35;
    if(active)band(y-5,34,GOLD);
    label(490,y,keycap,active?JADE:GOLD);
    label(541,y,action,active?JADE:PAPER);
}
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
    label(492,18,view==EDIT?groups[group]:titles[view],PAPER);
    label(580,18,v->play?"播放":"暂停",GOLD);
#if defined(PORTMASTER) || defined(ONION)
    const char *footer="长按SELECT";
#else
    const char *footer="MENU  菜单";
#endif
    char value[20];
    if(view==LISTEN){
        hint(0,"A",v->play?"暂停":"播放",0);
        hint(1,"←→","选曲",0);
        hint(2,"↑↓","速度",0);
        hint(3,"L/R","织体",0);
        hint(4,"L2","环境",0);
        hint(5,"R2","拂弦",held[R2]);
        hint(6,"X","再演绎",0);
        hint(7,"Y","编曲",0);
        hint(8,"B","跟弹",0);
        label(490,393,"SELECT 收藏",PAPER);
    }else if(view==LIVE){
        static const char *caps[]={"←","↓","↑","→","Y","X","A","R2"};
        for(int i=0;i<8;i++){
            int pitch=ls_white_pitch(v,4+i);
            snprintf(value,sizeof value,"%c%d","CCDDEFFGGAAB"[pitch%12],pitch/12-1);
            hint(i,caps[i],value,held[keys[i]]);
        }
        hint(8,"L/R","八度",0);hint(9,"L2","拂弦",held[L2]);
        footer="B  返回";
    }else if(view==EDIT){
        for(int i=0;i<4;i++){
            if(group==0||group==3){
                int n=group==0?v->now.knob[i]:ls_fx_position(&v->now,i);
                snprintf(value,sizeof value,"%d",n);
                hint(i,group?ls_spaces[i]:ls_labels[i],group&&!v->now.fx[i]?"自动":value,row==i);
            }else{
                char track[4];
                snprintf(track,sizeof track,"T%d",i+1);
                snprintf(value,sizeof value,"%d",v->now.level[i]);
                hint(i,track,v->now.muted>>i&1?"静音":i>=v->now.parts?"预选":
                    group==1?value:"参与",row==i);
            }
        }
        if(group==2)label(490,224,ls_part_name(&v->now,row,0),GOLD);
        hint(5,"←→","调整",0);
        hint(6,"L/R","换页",0);hint(7,"↑↓","选择",0);
        hint(8,"A","静音",0);hint(9,"X","合奏",0);
        footer="B  返回";
    }else if(view==BOOK){
        hint(0,"←→","选位",0);hint(1,"A",v->confirm?"确认覆盖":"存入",0);
        if(ls_occupied(v)){
            hint(2,"A","长按读取",0);
            hint(3,"Y","分享",0);
        }
        footer="B  返回";
    }else if(view==OPTIONS){
        snprintf(value,sizeof value,"%d 声部",v->now.parts);
        const char *items[]={ls_modes[v->playback],value,v->now.answer?"应答开":"应答关","二维码","退出"};
        for(int i=0;i<5;i++)hint(i,i==row?"→":"",items[i],i==row);
        hint(8,"↑↓","选择",0);hint(9,"A","确认",0);
        footer="B  返回";
    }else{
        label(490,90,"扫码打开",PAPER);
        label(490,128,"这次演绎",PAPER);
        footer="B  返回";
    }
    label(490,444,storage_error?"仅本次有效":footer,storage_error?GOLD:PALE);
}
