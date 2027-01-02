// SPDX-License-Identifier: AGPL-3.0-only
// Two 240px pages. Use the same left-to-right pad order as the scanner.
static void ls_elite_help(const LS_View *v){
    int en=v->english,pads=v->padGuide;
    const uint16_t ink=0x0925,paper=0xffdb,gold=0xfd08,jade=0x9734,rule=0x334b;
    ls_box(0,0,240,240,ink);
    ls_caption(7,4,en,pads?"打击垫":"演奏面板",pads?"Pads":"Performance",paper);
    ls_latin_text(233,4,-1,pads?"2 / 2":"1 / 2",ls_body,gold);
    ls_box(6,24,228,1,rule);
    ls_box(6,213,228,1,rule);
    ls_latin_text(7,218,0,"PATCH",ls_narrow,gold);
    ls_caption(47,218,en,"翻页","Next",paper);
    ls_latin_text(125,218,0,"GLOBE",ls_narrow,gold);
    ls_caption(166,218,en,"演奏","Play",paper);
    if(!pads){
        static const char *const rows[][3]={
            {"PLAY","播停","Play/pause"},{"REC","再演绎","New take"},{"REC...","上一版","Previous"},
            {"SEQ","续播","Mode"},{"SCALE","应答","Reply"},{"CHORD","声部","Parts"},
            {"REPEAT","环境","Ambience"},{"BT / ...","存 / 读","Save/load"},{"ARP","二维码","QR code"},
            {"K1","音量","Volume"},{"K2","速度","Tempo"},{"K3","织体","Style"},
            {"K4","选曲","Theme"},{"K5-8","页面","Page"},
            {"KNOB","乐器","Voices"},{"FADER","FX/音量","FX / levels"},
            {"FX...","恢复","Reset FX"},{"PATCH...","语言","Language"}
        };
        ls_box(119,30,1,177,rule);
        for(int i=0;i<18;i++){
            int x=i/9*120+6,y=31+i%9*20;
            ls_latin_text(x,y,0,rows[i][0],ls_narrow,gold);
            if(en)ls_latin_text(x+50,y,0,rows[i][2],ls_narrow,paper);
            else ls_text(x+50,y,rows[i][1],LS_SMALL,paper);
        }
        return;
    }
    static const char *const cn[]={
        "引子","呈示","变奏","高潮","回归","弦歌","长吟","击节",
        "声一","声二","声三","声四","全开","应答","环境","拂弦",
        "大锣","小锣","铜钹","碰铃","编钟","木鱼","梆子","止音",
        "大鼓","堂鼓","排鼓","板鼓","手鼓","滚大","滚板","重音"
    };
    static const char *const latin[]={
        "Intro","Main","Var","Peak","End","Sing","Air","Beat",
        "M1","M2","M3","M4","All","Call","Amb","Strm",
        "Luo","Xiao","Cym","Bell","Bian","Mu","Bang","Stop",
        "Da","Tang","Pai","Ban","Hand","Da+","Ban+","Acc"
    };
    for(int bank=0;bank<2;bank++){
        int y=29+bank*92;
        uint16_t accent=bank?gold:jade;
        ls_latin_text(6,y,0,bank?">":"<",ls_body,accent);
        ls_caption(23,y,en,bank?"锣鼓":"合奏 / 声一至四静音",bank?"Drums":"Ensemble / M1-M4 mute",accent);
        if(v->drums==bank)ls_box(224,y+5,7,7,accent);
        for(int i=0;i<16;i++){
            int x=4+29*(i%8),top=y+20+30*(i/8),id=bank*16+i;
            uint16_t fg=bank?(i%8==7?gold:paper):(i<5?jade:i<8?gold:paper);
            ls_box(x,top,27,27,rule);
            if(en)ls_latin_text(x,top+5,27,latin[id],ls_narrow,fg);
            else ls_text(x+3,top+7,cn[id],LS_COMPACT,fg);
        }
    }
}

static void ls_elite_tip(const LS_View *v){
    const uint16_t ink=0x0925,paper=0xffdb,gold=0xfd08;
    int i=v->msgValue,en=v->english;
    ls_box(16,82,208,34,ink);
    if(v->msg==L_PADS)
        ls_caption(32,91,en,i?"打击垫 / 锣鼓":"打击垫 / 合奏",i?"Pads / Drums":"Pads / Ensemble",paper);
    else if(v->msg==L_BANK)
        ls_caption(32,91,en,i?"推子 / 声部音量":"推子 / 空间",i?"Faders / Levels":"Faders / Space",paper);
    else{
        char label[]="F1";label[1]+=i;
        ls_latin_text(27,91,0,label,ls_body,gold);
        ls_caption(53,91,en,v->levels?"音量":ls_spaces[i],v->levels?"Level":ls_spaces_en[i],paper);
        if(v->faderPickup)ls_caption(126,91,en,"接管","Catch",paper);
        ls_number(211,91,v->faderTarget,gold);
    }
}
