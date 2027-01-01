// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// The OG reports directions as joystick buttons, not axes.
enum { A, B, X, Y, L1, R1, L2, R2, SELECT, START, MENU, VOL_UP, VOL_DOWN,
       UP, DOWN, LEFT, RIGHT, BUTTONS };
enum { LISTEN, LIVE, EDIT, BOOK, OPTIONS, SHARE };
static int view, row, group, quitting, menu_tap, held[BUTTONS], previous_view;
static int repeating=-1;
static uint32_t next_repeat;
static const int keys[]={LEFT, DOWN, UP, RIGHT, Y, X, A, R2};

static void tap(int b){
    input(1,b,1);input(1,b,0);
}
static void release_keys(void){
    for(int i=0;i<8;i++)input(2,ls_white[4+i],0);
    input(2,ls_black[10],0);
    ls.recTime=ls.ambTime=ls.v.saveTime=ls.v.confirm=0;
    repeating=-1;
}
static void change_view(int next){
    release_keys();
    view=next;row=0;group=0;
    tap(L_GLO);
    if(view==BOOK)tap(L_SAVE);
}
static void edit_group(int step){
    group=ls_wrap(group+step,4);
    tap(L_GLO);
    if(group==1||group==2)tap(L_EDIT);
    if(group==2)tap(L_EDIT);
    if(group==3)tap(L_FX);
}
static void adjust(int id){
    int delta=id==LEFT||id==DOWN?-1:1;
    if(view==LISTEN)input(0,id==LEFT||id==RIGHT?2:0,delta);
    if(view==EDIT)input(0,3+row,delta);
}

static void pad_action(int id,int down,uint32_t now){
    if((unsigned)id>=BUTTONS||held[id]==down)return;
    held[id]=down;
    if(id==VOL_UP||id==VOL_DOWN){menu_tap=0;return;}
    if(id==MENU){
        if(down)menu_tap=!held[VOL_UP]&&!held[VOL_DOWN];
        else if(menu_tap)change_view(view==OPTIONS?LISTEN:OPTIONS);
        return;
    }
    if(!down){
        if(repeating==id)repeating=-1;
        if(view==LIVE){
            for(int i=0;i<8;i++)if(keys[i]==id)input(2,ls_white[4+i],0);
        }
        if((view==LIVE&&id==L2)||(view==LISTEN&&id==R2))input(2,ls_black[10],0);
        if(view==LISTEN&&id==X)input(1,L_REC,0);
        if(view==LISTEN&&id==L2)input(1,L_LFO,0);
        if(view==BOOK&&id==A)input(1,L_SAVE,0);
        return;
    }
    if(view==SHARE){
        if(id==B||id==START){tap(L_ARP);view=previous_view;}
        return;
    }
    if(id==START){tap(L_PLAY);return;}
    if(view==BOOK){
        if(id==B||id==SELECT)change_view(LISTEN);
        else if(id==LEFT||id==RIGHT)tap(id==LEFT?L_DOWN:L_UP);
        else if(id==A)input(1,L_SAVE,1);
        else if(id==Y&&ls_occupied(&ls.v)){previous_view=view;tap(L_ARP);view=SHARE;}
        return;
    }
    if(id==B){
        change_view(view==LISTEN?LIVE:LISTEN);
        return;
    }
    if(view==LIVE){
        for(int i=0;i<8;i++)if(keys[i]==id)input(2,ls_white[4+i],1);
        if(id==L2)input(2,ls_black[10],1);
        if(id==L1||id==R1)tap(id==L1?L_DOWN:L_UP);
        if(id==SELECT)tap(L_SCL);
        return;
    }
    if(view==OPTIONS){
        if(id==UP||id==DOWN)row=ls_wrap(row+(id==UP?-1:1),6);
        if(id==A){
            if(row==0)tap(L_SEQ);
            if(row==1)tap(L_ENV);
            if(row==2)tap(L_SCL);
            if(row==3){
                ls.v.english^=1;
                save_profile();
            }
            if(row==4){previous_view=view;tap(L_ARP);view=SHARE;}
            if(row==5)quitting=1;
        }
        return;
    }
    if(view==EDIT){
        if(id==Y){change_view(LISTEN);return;}
        if(id==L1||id==R1)edit_group(id==L1?-1:1);
        if(id==UP||id==DOWN){row=ls_wrap(row+(id==UP?-1:1),4);return;}
        if(id==A)input(2,ls_black[5+row],1);
        if(id==X)input(2,ls_black[9],1);
    }else{
        if(id==A)tap(L_PLAY);
        if(id==SELECT)change_view(BOOK);
        if(id==Y)change_view(EDIT);
        if(id==L1||id==R1)input(0,1,id==L1?-1:1);
        if(id==X)input(1,L_REC,1);
        if(id==L2)input(1,L_LFO,1);
        if(id==R2)input(2,ls_black[10],1);
    }
    if(id>=UP){
        adjust(id);
        repeating=id;
        next_repeat=now+400;
    }
}
#if defined(PORTMASTER) || defined(ONION) || defined(GARLIC2)
// Some systems reserve Menu/Guide. A short Select still opens the book.
static int select_pending;
static uint32_t select_start;
static void button(int id,int down,uint32_t now){
    if(id!=SELECT){pad_action(id,down,now);return;}
    if(down){
        if(!select_pending)select_start=now;
        select_pending=1;
    }else if(select_pending){
        select_pending=0;
        pad_action(SELECT,1,now);pad_action(SELECT,0,now);
    }
}
#else
static void button(int id,int down,uint32_t now){pad_action(id,down,now);}
#endif
static void update_controls(uint32_t now){
#if defined(PORTMASTER) || defined(ONION) || defined(GARLIC2)
    if(select_pending&&now-select_start>=700){
        select_pending=0;
        change_view(view==OPTIONS?LISTEN:OPTIONS);
    }
#endif
    if(view==BOOK&&ls.v.page!=L_BOOK)view=LISTEN;
    if(repeating>=0&&(int32_t)(now-next_repeat)>=0){
        adjust(repeating);
        next_repeat=now+(view==LISTEN&&repeating>=LEFT?190:75);
    }
}
