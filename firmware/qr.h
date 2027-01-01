// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// QR Code Model 2, version 5, one byte segment. Foreground only.
// The LCD and the simulator share the same matrix and encoded URL.
#pragma once
#include "share.h"
enum {
    QR_N=37, QR_WORDS=134, QR_Q=LS_URL_MAX<=60,
    QR_DATA=QR_Q?62:86, QR_BLOCKS=QR_Q?4:2, QR_PARITY=QR_Q?18:24
};
static uint8_t qr_cell[QR_N][QR_N]; // bit 0 dark, bit 1 reserved
static char qr_url[LS_URL_MAX+1];

static uint8_t qr_mul(uint8_t x,uint8_t y){
    unsigned a=x,b=y,c=0;
    while(b){
        if(b&1)c^=a;
        b>>=1;
        a=(a<<1)^((a&128)?0x11d:0);
    }
    return c;
}
// Split into the two equal M blocks, or the two short and two long Q
// blocks, and interleave data and Reed-Solomon check symbols separately.
static void qr_encode(uint8_t *words,int length){
    uint8_t data[QR_DATA],gen[QR_PARITY+1]={1};
    data[0]=0x40|(length>>4);
    data[1]=(length&15)<<4;
    for(int i=0;i<length;i++){
        uint8_t ch=qr_url[i];
        data[i+1]|=ch>>4;data[i+2]=ch<<4;
    }
    for(int i=length+2;i<QR_DATA;i++)data[i]=((i-length)&1)?0x11:0xec;
    uint8_t root=1;
    for(int i=1;i<=QR_PARITY;i++){
        for(int j=i;j>0;j--)gen[j]^=qr_mul(gen[j-1],root);
        root=qr_mul(root,2);
    }
    int at=0;
    for(int b=0;b<QR_BLOCKS;b++){
        uint8_t rem[QR_PARITY]={0};
        int short_len=QR_DATA/QR_BLOCKS,len=short_len+(QR_Q&&b>=2);
        for(int j=0;j<len;j++){
            uint8_t value=data[at++];
            words[j*QR_BLOCKS+b-(j==short_len?2:0)]=value;
            uint8_t lead=rem[0]^value;
            for(int k=0;k<QR_PARITY;k++)
                rem[k]=(k+1<QR_PARITY?rem[k+1]:0)^qr_mul(lead,gen[k+1]);
        }
        for(int k=0;k<QR_PARITY;k++)words[QR_DATA+k*QR_BLOCKS+b]=rem[k];
    }
}
static void qr_function(int x,int y,int bit){qr_cell[y][x]=2|(bit&1);}
static void qr_target(int x,int y,int radius){
    for(int j=-radius;j<=radius;j++)for(int i=-radius;i<=radius;i++){
        if((unsigned)(x+i)>=QR_N||(unsigned)(y+j)>=QR_N)continue;
        int a=i<0?-i:i,b=j<0?-j:j,r=a>b?a:b;
        qr_function(x+i,y+j,radius==4?r!=2&&r!=4:r!=1);
    }
}
static void qr_format(int mask){
    unsigned data=(QR_Q?24:0)|mask,bch=data;
    for(int i=0;i<10;i++)bch=(bch<<1)^((bch&512)?0x537:0);
    unsigned bits=((data<<10)|bch)^0x5412;
    for(int i=0;i<15;i++){
        int bit=bits>>i;
        if(i<8)qr_function(8,i+(i>=6),bit);
        else qr_function(14-i+(i==8),8,bit);
        if(i<8)qr_function(QR_N-1-i,8,bit);
        else qr_function(8,QR_N-15+i,bit);
    }
    qr_function(8,QR_N-8,1);
}
static void qr_place(const uint8_t *words){
    for(int y=0;y<QR_N;y++)for(int x=0;x<QR_N;x++)qr_cell[y][x]=0;
    for(int i=0;i<QR_N;i++){
        qr_function(6,i,!(i&1));qr_function(i,6,!(i&1));
    }
    qr_target(3,3,4);qr_target(QR_N-4,3,4);qr_target(3,QR_N-4,4);
    qr_target(QR_N-7,QR_N-7,2);
    qr_format(0);
    int bit=0,up=1;
    for(int right=QR_N-1;right>0;right-=2,up=!up){
        if(right==6)right--;
        for(int row=0;row<QR_N;row++)for(int k=0;k<2;k++){
            uint8_t *p=&qr_cell[up?QR_N-1-row:row][right-k];
            if(*p&2)continue;
            if(bit<QR_WORDS*8)*p=(words[bit/8]>>(7-bit%8))&1;
            bit++; // The last seven modules are zero before masking.
        }
    }
}
static void qr_toggle(int mask){
    for(int y=0;y<QR_N;y++)for(int x=0;x<QR_N;x++){
        if(qr_cell[y][x]&2)continue;
        int m;
        switch(mask){
        case 0:m=(x+y)%2;break;
        case 1:m=y%2;break;
        case 2:m=x%3;break;
        case 3:m=(x+y)%3;break;
        case 4:m=(y/2+x/3)%2;break;
        case 5:m=x*y%2+x*y%3;break;
        case 6:m=(x*y%2+x*y%3)%2;break;
        default:m=((x+y)%2+x*y%3)%2;break;
        }
        if(!m)qr_cell[y][x]^=1;
    }
}
static int qr_score(void){
    int penalty=0,dark=0;
    for(int pass=0;pass<2;pass++)for(int i=0;i<QR_N;i++){
        unsigned bits=0;
        int last=-1,run=0;
        for(int j=0;j<QR_N;j++){
            int c=(pass?qr_cell[j][i]:qr_cell[i][j])&1;
            run=c==last?run+1:1;last=c;
            penalty+=run==5?3:run>5;
            bits=((bits<<1)|c)&2047;
            if(j>=10&&(bits==0x05d||bits==0x5d0))penalty+=40;
            if(pass)continue;
            dark+=c;
            if(i&&j&&c==(qr_cell[i-1][j]&1)&&c==(qr_cell[i][j-1]&1)&&
               c==(qr_cell[i-1][j-1]&1))penalty+=3;
        }
    }
    int diff=dark*20-QR_N*QR_N*10;
    return penalty+(diff<0?-diff:diff)/(QR_N*QR_N)*10;
}
static void qr_prepare(const LS_Slot *s){
    static LS_Slot cached;
    int equal=qr_url[0]!=0;
    for(unsigned i=0;equal&&i<sizeof *s;i++)equal=cached.bytes[i]==s->bytes[i];
    if(equal)return;
    cached=*s;
    int length=ls_share_url(s,qr_url);
    uint8_t words[QR_WORDS];
    qr_encode(words,length);
    qr_place(words);
    int min=0x7fffffff,best=0;
    for(int mask=0;mask<8;mask++){
        qr_format(mask);qr_toggle(mask);
        int score=qr_score();
        if(score<min){best=mask;min=score;}
        qr_toggle(mask);
    }
    qr_format(best);qr_toggle(best);
}
