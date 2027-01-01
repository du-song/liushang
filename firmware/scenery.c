// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// Liushang, 240 px. Standalone integer renderer shared by WebAssembly and FM-1.
// Coordinates are in the full painting. Its middle 144 rows form the panel inset.
// No image assets, heap, libc, floating point, or shared musical random state.
#include <stdint.h>
#include "seal.h"
#ifdef INK_STORAGE
// The Liushang board owns the existing graphics canvas during playback.
// SPI transfers must use a separate stripe, never this cached picture.
typedef char ink_storage_size_check[(sizeof(INK_STORAGE)>=240*240)?1:-1];
static uint8_t *const paper=(uint8_t *)(INK_STORAGE);
#else
static uint8_t paper[240*240];
#endif
static uint16_t ink_table[256];
static uint32_t stroke_seed;
static int air,wind,level,season;
static int ia(int n){return n<0?-n:n;}
static int bound(int x,int a,int b){return x<a?a:x>b?b:x;}
static unsigned salt(void){
    uint32_t z=stroke_seed;
    z^=z<<13;z^=z>>17;z^=z<<5;
    return stroke_seed=z;
}
static int roll(int range){return (int)(((salt()>>16)*(unsigned)range)>>16);}
static int trem(int n){return roll(2*n+1)-n;}
static int wave(int n){
    int x=(n&127)-64;
    int a=64-x*x/64;
    return (n&128)?-a:a;
}
static int mixi(int a,int b,int t,int n){return a+(b-a)*t/n;}
static uint16_t pigment(int r,int g,int b){
    return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));
}
static void wash(int a,int b,uint32_t lo,uint32_t hi){
    for(int i=a;i<=b;i++){
        int k=i-a,n=b-a;
        ink_table[i]=pigment(mixi(lo>>16,hi>>16,k,n),mixi((lo>>8)&255,(hi>>8)&255,k,n),mixi(lo&255,hi&255,k,n));
    }
}
// Eight pigments per score: ink, half ink, vapour, ground, paper, cinnabar,
// light and a mineral accent. 0..191 watercolour, 192..220 warm, 221..223 seal, 224..255 mineral.
static const uint32_t pigments[][8]={
 {0x092629,0x29544d,0x7a9b81,0xd5cf9f,0xfff5d7,0xb23620,0xffc56c,0x4d9982},
 {0x241920,0x574047,0x888387,0xc6c2bc,0xf4e7d9,0x9b1b21,0xffb69a,0xfbebe0},
 {0x0e2425,0x2b5451,0x759888,0xd8ce9e,0xffedc7,0xaa321b,0xffba59,0x367e86},
 {0x191d26,0x565760,0x9c9490,0xe9c8a0,0xfff2da,0xb44524,0xffc67a,0xa47550},
 {0x060f1c,0x1f3546,0x4d6772,0xaeaaa0,0xffebbf,0xae321e,0xffdf86,0x345965},
 {0x0b1722,0x263e50,0x617776,0xbdbba1,0xfff3c7,0xae3823,0xffd583,0x376269},
 {0x2a191d,0x7b4532,0xba7949,0xe6b46b,0xffe6ad,0x86251a,0xffaf37,0x604042},
 {0x0c2c35,0x215665,0x69948d,0xd9c9a1,0xfff2d0,0xb03b23,0xffb846,0x3d8383},
 {0x101d1a,0x355349,0x83967b,0xd9cea2,0xfff4d6,0xa22113,0xffb846,0x9b5135},
 {0x102634,0x32556a,0x7c999f,0xc5d0c6,0xf7f1dd,0x9f261e,0xf2a85b,0x438796},
 {0x090f18,0x293646,0x60798a,0xb9bab0,0xffefd0,0x91201a,0xff6623,0x4c4d56},
 {0x111a2a,0x354559,0x728998,0xc7cfc8,0xffeed3,0xb64618,0xffc06e,0x486475},
 {0x301d1e,0x684332,0xb5794a,0xe5b97f,0xffeac1,0x8e311f,0xffb35c,0x778246},
 {0x122d31,0x406b58,0x8caf83,0xe3dfc6,0xfffcf2,0xb14140,0xffb9ad,0xabbd57},
 {0x061927,0x104455,0x10233c,0x708a9c,0xffd69b,0x812953,0xfff9f4,0xffe17a},
 {0x07191e,0x244142,0x526b63,0xa19a76,0xe1cd91,0xbf3519,0xffab3d,0x967837}
};
static void palette(int id){
    const uint32_t *p=pigments[id];
    for(int j=0;j<4;j++)wash(48*j,48*j+47,p[j],p[j+1]);
    wash(192,206,p[5],p[6]);wash(207,223,p[6],0xfff4ce);
    wash(224,240,p[1],p[7]);wash(241,255,p[7],p[4]);
    // Same cinnabar paste on every paper.
    for(int i=1;i<=3;i++)ink_table[220+i]=ls_seal_rgb[i];
}
// Local movement saves 8 x 8 tiles. Sparse rain spans the whole screen,
// so reuse that same space as a reverse-order undo log for individual dots.
enum { tile_limit=192, trace_limit=tile_limit*66/3 };
static union {
    struct { uint8_t pixels[tile_limit][64]; uint16_t key[tile_limit]; } paint;
    struct { uint16_t at[trace_limit]; uint8_t old[trace_limit]; } rain;
} under
#ifdef INK_STORAGE
__attribute__((section(".pool")))
#endif
;
static uint8_t marked[30*30];
static int tiles,traces,moving,flipped,subject;
static uint32_t last_tick;
static void copy_tile(uint8_t *to,int stride,const uint8_t *from,int step){
    for(int j=0;j<8;j++)
        for(int i=0;i<8;i++)to[j*stride+i]=from[j*step+i];
}
static uint8_t *tile_at(int key){
    return paper+(key/30)*8*240+(key%30)*8;
}
static void clear_motion(void){
    while(traces){
        int i=--traces;
        paper[under.rain.at[i]]=under.rain.old[i];
    }
    while(tiles){
        int k=under.paint.key[--tiles];
        marked[k]=0;
        copy_tile(tile_at(k),240,under.paint.pixels[tiles],8);
    }
}
static void speck(int x,int y,int c){
    if((unsigned)x>=240||(unsigned)y>=240)return;
    if(moving){
        if(flipped)x=239-x;
        if(x<31&&y>=192)return; // keep the seal clear
        if(subject==10){
            int at=y*240+x;
            if(traces==trace_limit||paper[at]==c)return;
            under.rain.at[traces]=(uint16_t)at;
            under.rain.old[traces++]=paper[at];
            paper[at]=(uint8_t)c;
            return;
        }
        int k=(y/8)*30+x/8;
        if(!marked[k]){
            if(tiles==tile_limit)return;
            marked[k]=1;
            under.paint.key[tiles]=(uint16_t)k;
            copy_tile(under.paint.pixels[tiles++],8,tile_at(k),240);
        }
    }
    paper[y*240+x]=(uint8_t)c;
}
static void span(int x,int b,int y,int c){
    if((unsigned)y>=240)return;
    if(x<0)x=0;
    if(b>239)b=239;
    if(moving){while(x<=b)speck(x++,y,c);}
    else while(x<=b)paper[y*240+x++]=(uint8_t)c;
}
static void ibox(int x,int y,int w,int h,int c){
    for(int j=y;j<y+h;j++)span(x,x+w-1,j,c);
}
static void dot(int cx,int cy,int r,int c){
    int edge=r;
    for(int j=0;j<=r;j++){
        while(edge*edge+j*j>r*r)edge--;
        span(cx-edge,cx+edge,cy+j,c);
        if(j)span(cx-edge,cx+edge,cy-j,c);
    }
}
static void line(int x,int y,int a,int b,int c){
    int dx=ia(a-x),dy=-ia(b-y),sx=x<a?1:-1,sy=y<b?1:-1,e=dx+dy;
    for(;;){
        speck(x,y,c);if(x==a&&y==b)break;
        int t=e*2;
        if(t>=dy){e+=dy;x+=sx;}
        if(t<=dx){e+=dx;y+=sy;}
    }
}
// Tapered brush. Pigment skips break up the outer edge, not the backbone.
static void stroke(int x,int y,int a,int b,int r,int end,int c){
    int n=ia(a-x)+ia(b-y)+1;
    for(int i=0;i<=n;i++){
        int u=mixi(x,a,i,n),v=mixi(y,b,i,n),w=mixi(r,end,i,n);
        dot(u,v,w,c);
        if(w&&roll(4)==0){int m=trem(w+1);speck(u+m,v+trem(w+1),c);}
    }
}
static void veil(int cx,int cy,int rx,int ry,int amount){
    for(int j=-ry;j<=ry;j++)for(int i=-rx;i<=rx;i++){
        int x=cx+i,y=cy+j;
        if((unsigned)x>=240||(unsigned)y>=240)continue;
        int d=256-i*i*256/(rx*rx)-j*j*256/(ry*ry);
        if(d>0){
            uint8_t *q=&paper[y*240+x];
            if(*q<192)*q=bound(*q+amount*d*d/65536,0,191);
        }
    }
}
static void sky(int top,int rim){
    for(int y=0;y<240;y++){
        int c=mixi(top,rim,bound(y,0,level),level);
        int fog=wave(y*5+air)/12+wave(y*13+wind)/32;
        for(int x=0;x<240;x++){
            int col=c+fog+wave(2*y+x/4)/14+wave(y*9+x/9)/23;
            speck(x,y,bound(col,0,184));
        }
    }
}
// Called only for the two moons and two sunsets. Zero selects a solar wash.
static void sky_disc(int cx,int cy,int r,int moon){
    veil(cx,cy,r*3,r*3,moon?26:16);
    if(moon)veil(cx,cy,r+6,r+6,17);
    else if(subject==6)wash(224,255,0xff9942,0xd7451e);
    else wash(224,255,0xffefbc,0xffb059);
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
        int d=r*r-i*i-j*j;
        if(d<0)continue;
        if(subject==4){
            int u=i-r/2,v=j+r/3;
            if(u*u+v*v<r*r)continue;
        }
        int grain=(int)((unsigned)(i*137+j*71+i*j*67)&15)-6;
        int color=moon?moon-(d<r?3:0):224+bound(((r+j)*64/r+grain)/4,0,31);
        speck(cx+i,cy+j,color);
    }
}
// Distant ridges in dilute bands, then rock faces in broken vertical strokes.
static void ridge(int base,int height,int tint,int fade,int centre,int width,int rough){
    int offset=roll(256),slope=0,roughness=0;
    // A crooked spine, a shoulder and a broken spur. Change the slopes on
    // opposite sides independently so a range never repeats a triangular peak.
    int left=width+trem(width/4),right=width+trem(width/3);
    int bend=trem(18),shoulder=trem(9)+width/2;
    for(int x=0;x<240;x++){
        int u=x-centre+wave(x*2+offset)/5+wave(x*5+offset)/10+
              wave(x*11+offset)/20+wave(x*19+offset)/32;
        int b=bound(256-ia(u)*256/(u<0?left:right),0,256);
        int side=bound(163-ia(u-shoulder)*320/width,0,163);
        b=b*b*(768-2*b)/65536;
        if(side>b)b=side;
        int shape=wave(x+offset+26)/4+wave(3*x+air)/5+wave(x*7+wind)/10+bend;
        slope=(slope*3+trem(rough+2)*2)/5;
        roughness=(roughness*7+slope*3)/8;
        int y0=bound(base-height*(b+shape)/256+roughness,-32,subject==11?239:218);
        int stripe=trem(4),length=level-y0;
        if(length<1)continue;
        for(int y=y0;y<=level;y++){
            int d=y-y0;
            int v=mixi(tint,fade,d*d,length*length);
            v+=(stripe+wave(x*5+(y/6)+offset)/12)*(length-d)/length;
            speck(x,y,bound(v,1,188));
        }
        if(rough>1){
            if(roll(4)==0){
                int n=1+roll(5);
                for(int j=0;j<n;j++)span(x-trem(1),x+1,y0-j,bound(tint-12+j,2,170));
            }
            for(int k=0;k<3;k++){
                int y=y0+roll(length),a=x+trem(2);
                if(y<level-8&&roll(3)){
                    int b=y+roll(7);
                    line(a,y,a-2,b,bound(tint+trem(12)+(fade-tint)*(y-y0)/length,3,182));
                }
            }
        }
    }
}
// Scatter the highlights across unlit water, using the same number of
// brush samples as a reflection so the shoreline keeps its seeded shape.
enum { diffuse_water=-1 };
static void lake(int rim,int foot,int reflection,int glow){
    for(int y=level;y<240;y++){
        int c=mixi(rim,foot,y-level,240-level),d=y-level;
        for(int x=0;x<240;x++)
            speck(x,y,bound(c+wave(y*18+x/4)/16+wave(y*5-x/6)/17,1,186));
        for(int j=0;j<17;j++){
            int x=roll(240);
            int b=x+roll(4+d/7);
            span(x,b,y,bound(c+trem(14),1,188));
        }
        if((glow||reflection==diffuse_water)&&roll(5)){
            int r=4+d/5;
            if(reflection==diffuse_water){
                int x=roll(240),w=roll(r);
                span(x,x+w,y,bound(c+trem(12),1,188));
            }else{
                int x=reflection+trem(r),a=x-roll(r);
                span(a,x+roll(r),y,glow);
            }
        }
    }
}
static void bank(int right,int reach,int y0,int depth,int c){
    int drift=0;
    for(int k=0;k<reach;k++){
        int x=right?239-k:k;
        drift=bound(drift+trem(2),-5,5);
        int h=bound((reach-k)*depth/reach+drift+wave(k*5)/13,0,80);
        for(int j=0;j<=h;j++)speck(x,y0-j,bound(c+roll(9)+j/3,0,175));
        if(roll(3)==0){
            int l=roll(9);
            int b=x+roll(8);
            span(x-l,b,y0+1+roll(6),c+18);
            int r=roll(4);dot(x,y0-h,r,c+roll(10));
        }
    }
}
static void needlebunch(int x,int y,int n,int c){
    for(int j=0;j<n*3;j++){
        int dx=trem(n),dy=trem(n/3+1);
        int u=x+dx+trem(2),v=y+dy-roll(3);
        line(x+dx,y+dy,u,v,bound(c+trem(9),1,170));
    }
}
static void pine(int x,int y,int h,int lean,int c){
    int bx=x,by=y,r=h/39;
    for(int k=1;k<=6;k++){
        int nx=x+lean*k/6+trem(1+h/30),ny=y-h*k/6;
        stroke(bx,by,nx,ny,r*(7-k)/6,r*(6-k)/6,c);
        bx=nx;by=ny;
        if(k<2)continue;
        for(int sign=-1;sign<=1;sign+=2){
            int n=h*(9-k)/27+roll(3),u=nx+sign*n,v=ny+trem(h/14);
            line(nx,ny,u,v,c);line(u-sign*n/2,ny,u,v-3,c);
            needlebunch(u,v-2,n/2+2,c);
            needlebunch(nx+sign*n/2,v-4,n/2+1,c);
        }
    }
    needlebunch(bx,by-1,h/8+2,c);
}
static struct {int x,y,n,w,ink;} flight;
static void flock(int x,int y,int count,int wide,int c){
    flight.x=x;flight.y=y;flight.n=count;flight.w=wide;flight.ink=c;
}
// Independent wing beats break into a glide. A pair of bent strokes gives
// even the six-pixel silhouettes a shoulder and a trailing wing tip.
static void distant_birds(int t){
    for(int i=0;i<flight.n;i++){
        int w=flight.w+1+(i*17+air)%3;
        int x=(flight.x+16+i*(10+flight.w*2)+272-(t/3)%272)%272-16;
        int y=flight.y+ia(i-flight.n/3)*4+(i*7+air)%5-2+wave(3*t+33*i)/25;
        int phase=t+13*i,beat=(phase%54<34)?wave(13*phase):26;
        int h=beat*w/78,ink=flight.ink;
        for(int s=-1;s<=1;s+=2){
            int elbow=x+s*(w+1)/2,top=y-h/2-1;
            line(x,y,elbow,top,ink);
            line(elbow,top,x+s*w,y-h+(s>0),ink);
        }
        span(x-1,x+1,y,ink);
    }
}
// The wings are painted as closed silhouettes. Follow both edges from the
// shoulder to the wrist and primaries, then fill every covered scanline.
typedef struct { int8_t x,y; } wing_point;
static void wing(int x,int y,int w,int phase,int side,int c){
    int bend=wave(phase),fan=wave(phase-23);
    int wrist=side>0?w/3:-w/2,tip=side>0?w*7/6:-w*4/5;
    int rise=-w*(bend+14)/132,reach=rise-w*fan/97;
    int chord=w/2,outer=(reach<rise?-1:1);
    // At a level glide the projected chord is narrow, never transparent.
    int depth=side>0?2:1;
    wing_point edge[]={
        {-w/4,-1},{wrist-w/5,rise+outer},
        {(wrist+tip)/2-w/8,(rise+reach)/2+outer},{tip,reach},
        {tip+(side>0?0:w/6),reach-outer*depth},{(3*tip+wrist)/4+w/5,(3*reach+rise)/4-outer*depth},
        {wrist+chord,rise-outer*depth},{w*2/5,1}
    };
    // Coordinates stay local to the bird. At the largest size (18 px)
    // even the fully raised tips are within 26 rows of the shoulder.
    wing_point extent[53];
    int top=26,bottom=-26;
    for(int j=0;j<53;j++){extent[j].x=32;extent[j].y=-32;}
    for(int j=0;j<8;j++){
        wing_point a=edge[j],b=edge[(j+1)%8];
        int length=ia(b.x-a.x)+ia(b.y-a.y)+1;
        for(int i=0;i<=length;i++){
            int u=mixi(a.x,b.x,i,length),v=mixi(a.y,b.y,i,length);
            wing_point *row=&extent[v+26];
            if(u<row->x)row->x=u;
            if(u>row->y)row->y=u;
            if(v<top)top=v;
            if(v>bottom)bottom=v;
        }
    }
    for(int v=top;v<=bottom;v++){
        wing_point row=extent[v+26];
        int shade=bound(10-ia(v)*14/w,0,10);
        span(x+row.x,x+row.y,y+v,c+shade);
        if(row.y-row.x>=3)speck(x+row.y,y+v,c);
    }
}
// A continuous taper from breast to tail, with a slender, extended neck.
static void goose(int t,int x,int y,int w,int delay){
    int f=t+delay,run=f%66;
    // Three continuous beats, then extend both wings into a shallow glide.
    int phase=run<42?run*768/42+25:25+wave((run-42)*256/24)/10;
    y+=wave(f*4)/15-wave(phase)/40;
    int c=w<15?23:7;
    wing(x-1,y,w,phase,-1,c+15);
    int a=x-w-2,b=y+(w>=15?wave(f*3)/48-1:0);
    for(int i=-1;i<1+(w>=15);i++)line(a,b+i,x-w/4,y+i,c);
    dot(a,b,w>=15?2:1,c);span(a-2-w/7,a-2,b+1,193);
    if(w>=15){speck(a+1,b+1,146);speck(a-1,b-1,102);}
    for(int i=-w/2;i<=w*3/4;i++){
        int r=bound((w+1)/6-(i*i*9)/(w*w),1,3);
        int v=y-(i>0?i*3/w:0);
        line(x+i,v-r,x+i,v+r,c+(i>w/3?2:9));
        if(r>=2)speck(x+i,v+r,c+62);
    }
    wing(x+1,y,w,phase,1,c);
}
static void near_geese(int t){
    for(int j=2;j>=0;j--){
        int x=(148+wind/2-season*9+49*j+30+300-t%300)%300-30;
        int y=86+season*12+wave(t+109)/14+(174-x)/12-(j==1?20:j==2?10:0);
        goose(t,x,y,j==2?10:j?13:18,j==2?45:j?18:3);
    }
}
static void skiff(int x,int y,int w,int sail,int warm){
    for(int j=0;j<3;j++)span(x-w+j*3,x+w-j*3,y+j,12);
    line(x-w-2,y-2,x-w,y,18);line(x+w,y,x+w+2,y-2,18);
    if(sail){
        int h=w*2;
        line(x-1,y,x-1,y-h-3,18);
        for(int j=0;j<h-3;j++){
            int a=w*(h+j)/(h*3);
            span(x,x+a,y-h+j,180+j%6);
            if(j%6==0)span(x,x+a,y-h+j,128);
        }
        line(x-1,y-h-3,x+w-1,y,43);
    }else{
        ibox(x-w/2,y-5,w/2+4,5,27);span(x-w/2-2,x+5,y-5,4);
        ibox(x-3,y-4,4,4,warm?208:157);
    }
    int p=x+w/2;
    line(p,y-6,p-2,y,7);span(p-2,p+2,y-7,15);speck(p,y-8,2);
    line(p-3,y-8,p+7,y+5,9);
    for(int j=0;j<8;j++){
        int width=warm?4:w;
        int a=x-roll(width),b=x+roll(width);
        span(a,b,y+4+roll(6),warm?196:92);
    }
}
// Sample the painted windows, before drawing any foreground lamps. Reflections
// are authored in picture coordinates, but the cached painting may be mirrored.
static int scene_pixel(int x,int y){
    return paper[y*240+(flipped?239-x:x)];
}
static void glint(int x,int y,int w,int c){
    int boat=36+season*31;
    for(int i=x-w;i<=x+w;i++){
        if(y>=172&&y<=190&&ia(i-boat)<16)continue;
        int base=scene_pixel(i,y);
        if(base>=23&&base<150)speck(i,y,c);
    }
}
static void window_light(int t,int cx,int row,int r,int count){
    for(int j=0;j<count;j++){
        int x=cx+(j*29+air+j*j*7/23)%(2*r)-r;
        int pane=scene_pixel(x,row);
        if(pane<192||pane>208)continue;
        int y=174+(j*47+air+j*j*3/17)%44,phase=t*6+y*18+x*3;
        int pulse=wave(phase);
        if(pulse< -25)continue;
        glint(x+wave(phase-y)/24,y,1+(pulse+25)/32,194+(pulse+25)/10);
    }
}
static void eave_light(int x,int phase){
    int a=x+wave(phase)/30;
    line(x,139,a,146,7);
    dot(a,149,4,192);dot(a,149,3,199);dot(a,149,2,205);
    span(a-2,a+2,145,8);span(a-2,a+2,153,8);
    line(a,154,a+wave(phase-26)/49,157,195);
    for(int j=0;j<6;j++){
        int p=phase+j*57;
        if(wave(p)>-22)glint(a+wave(p+40)/29,175+j*4,1+j%2,197+wave(p)/16);
    }
}
// The reflection starts below the crescent. Raising the moon pulls the
// brightest streaks towards the viewer, on the same vertical axis.
static int crescent_x(void){return 135+wind/3-6*season;}
static int crescent_y(void){return 77-2*season;}
static void river_lights(int t){
    int centre=116+wind/2;
    // A cool, narrow path under the crescent, independent of the windows.
    for(int j=0;j<23;j++){
        int phase=t*4+37*j+air;
        int x=crescent_x()+wave(phase+9*j)*(j+9)/185;
        int y=172+(92-crescent_y())/3+3*j+wave(phase)/48;
        if(y>=240)continue;
        if(wave(phase)>-32)glint(x,y,1+j%4,237+wave(phase)/5);
    }
    if(season){
        window_light(t,centre,147,36,season==3?82:52);
        window_light(t,183+wind/2,137,12,20);
        eave_light(centre-37,t*6);
        eave_light(centre+37,t*6+52);
    }else eave_light(centre-3,t*5+68);
}
static void moonlight(int t){
    int centre=130-wind;
    for(int j=0;j<12;j++){
        int x=centre+(j*29+air)%21-10+wave(t*3+j*22)/9;
        int y=174+j*5+wave(t*4+j*13)/38;
        int b=wave(t*6+46*j);
        if(b>0)span(x,x+1+b/8,y,169+b/3);
    }
}
// 酒狂. The far bamboo is laid in a dilute wash. The near leaves are made
// with one curved stroke, pressing down then lifting the brush at the tip.
static void blade(int x,int y,int dx,int dy,int width,int ink){
    int n=ia(dx)+ia(dy)+1;
    int vertical=ia(dy)>ia(dx),px=x,py=y;
    for(int j=0;j<=n;j++){
        int u=x+dx*j/n,v=y+dy*j/n;
        int curve=4*j*(n-j)/(n*10);
        if(vertical)u+=(dx<0?-curve:curve)/2;
        else v-=curve;
        int r=(width*7*j*(n-j)*(n-j)+n*n*n/3)/(n*n*n);
        line(px,py,u,v,ink);px=u;py=v;
        if(vertical)span(u-r,u+r,v,ink);
        else line(u,v-r,u,v+r,ink);
    }
}
static void cane(int x,int y,int leaning,int r,int ink){
    int base=x,h=26+r*4+roll(12),dy=roll(h);
    for(int j=0;j<=y+8;j++){
        int u=base+leaning*j/208;
        int node=(j+dy)%h;
        for(int i=-r;i<=r;i++){
            int shade=ink+mixi(0,16,r-i,r*2)+trem(2);
            speck(u+i,y-j,node<2?ink+28:shade);
        }
        if(node==2||node==h-1)span(u-r-1,u+r+1,y-j,ink);
        if(node==1)span(u-r,u,y-j,ink+39);
        if(node==3&&j>25){
            int sign=roll(2)?1:-1;
            int a=u+sign*(12+roll(13)),b=y-j-11-roll(12);
            line(u,y-j,a,b,ink+7);
            for(int k=-1;k<=1;k++){
                int reach=sign*(12+roll(12)),dip=9+k*13+trem(4);
                blade(a,b,reach,dip,1+r/4,ink+roll(17));
            }
        }
    }
}
static void oval(int x,int y,int w,int h,int c){
    int r=w;
    for(int j=0;j<=h;j++){
        while(r*r*h*h+j*j*w*w>w*w*h*h)r--;
        span(x-r,x+r,y+j,c);
        if(j)span(x-r,x+r,y-j,c);
    }
}
static void foreground(void){
    line(243,153,208,180,12);line(208,180,179,195,13);
    blade(231,162,-23,35,3,9);blade(231,162,-4,32,3,20);
    blade(222,173,-42,10,3,17);blade(222,173,-24,47,3,8);
    blade(207,182,-18,49,3,10);blade(207,182,-40,25,3,13);
    blade(188,190,-37,11,2,20);blade(188,190,-26,34,2,4);
    line(242,216,212,204,9);blade(219,207,-22,41,3,10);
    blade(226,210,-12,33,3,14);blade(217,207,-42,22,2,7);
}
// A pale shelf of rock over the creek. The flask is a small detail on the
// bank, visible above the controls, far from the fixed seal.
static void ledge(void){
    for(int x=0;x<240;x++){
        int u=bound(135-x,0,135);
        int y=155+u*u/94+(198-x)/16+wave(9*x+air)/23+wave(3*x)/14;
        int lip=y+23+wave(6*x)/20;
        for(int i=y;i<240;i++){
            int d=i-lip;
            int c=d<0?126+wave(i*9+x/2)/9:58+wave(x*7+i)/5-d/2;
            if(d==0)c=92;
            speck(x,i,bound(c+trem(8),4,169));
        }
        if(roll(4)==0){
            int h=5+roll(15);
            line(x,lip,x-3,lip+h,38+roll(16));
            int v=y+2+roll(17);
            span(x-5,x+1,v,109+roll(39));
        }
    }
    for(int j=0;j<14;j++){
        int x=roll(145)+104,y=186+roll(43);
        for(int i=0;i<15;i++){
            int a=x+trem(11),b=y+trem(5),r=roll(3);
            dot(a,b,r,roll(32));
        }
    }
}
static int flask_x(void){return 156+wind/2;}
static void fallen_flask(void){
    int x=flask_x(),y=166;
    oval(x-1,y+8,20,3,85);
    // Low curved spout, a loop handle above the shoulder and a raised foot.
    line(x-5,y+1,x-14,y+6,225);line(x-5,y+2,x-14,y+7,230);
    line(x-14,y+6,x-21,y+6,227);line(x-14,y+7,x-21,y+7,236);
    oval(x+2,y-8,9,7,226);oval(x+2,y-8,7,5,133);
    line(x-5,y-12,x+6,y-14,239);
    for(int i=-16;i<=11;i++){
        int h=i< -10?3:(i< -1?3+(i+11)*6/10:9-i*i/21);
        int a=x+i,b=y-i/7;
        line(a,b-h,a,b+h,231+wave(i*8+109)/21);
        speck(a,b+h,225);
        speck(a,b-h,227);
        if(i>=-9&&i<=5)span(a,a,b-h+1,241+wave(8*i)/13);
    }
    line(x-7,y-3,x-2,y-6,245);
    span(x-1,x+3,y-6,242);speck(x-4,y-3,248);
    ibox(x+10,y-6,3,11,227);line(x+12,y-5,x+12,y+3,236);
    ibox(x-17,y-2,2,10,225);line(x-17,y-1,x-17,y+5,241);
    line(x-15,y-2,x-12,y+6,193);line(x-14,y-2,x-11,y+6,196);
    // The wet cord drops from the collar, then lies in the rock's shadow.
    dot(x-14,y-2,2,192);
    line(x-15,y-1,x-16,y+7,193);line(x-14,y,x-15,y+7,197);
    line(x-16,y+7,x-12,y+10,192);line(x-15,y+7,x-12,y+9,196);
    span(x-12,x-9,y+10,193);line(x-9,y+10,x-5,y+9,192);
    span(x-7,x-4,y+10,195);
    span(x-31,x-20,y+8,200);span(x-26,x-21,y+7,208);
    span(x-36,x-34,y+9,201);
}
static void grove(int s){
    level=126+air%7;
    wash(224,255,0x1c1518,0xd4934b);
    // Empty sky opens into a bend of water between the two bamboo banks.
    sky(105+s*7+season*4,184);
    ridge(114,73,112,181,140+wind-5*season,99,1);
    ridge(136,78+s*3,86,165,39,86,2);
    ridge(144,63,75,153,204,76,1);
    veil(118,112,108,34,22);
    lake(150,56,0,0);
    bank(0,83,141,19,56);
    bank(1,79,149,22,43);
    for(int j=0;j<10;j++){
        int x=roll(50)-9,r=1+roll(2),lean=trem(54);
        cane(x,143,lean,r,52+roll(30));
    }
    for(int j=0;j<8;j++){
        int x=211+roll(40),lean=trem(55);
        cane(x,151,lean,1,56+roll(29));
    }
    bank(0,69,166,36,29);
    bank(1,58,161,35,32);
    for(int i=0;i<11;i++){
        int a=12+roll(78),b=157+roll(54),w=3+roll(10);
        oval(a,b,w,1+w/3,30);span(a-w,a+w,b+1,64);
        span(a-w-2,a+w+4,b+3,114);
    }
    cane(5,157,48,4,12);cane(49,163,-57,3,24);
    cane(217,152,-42,4,16);cane(226,156,17,6,12);
    ledge();fallen_flask();foreground();
}
static void bamboo_sprig(int x,int y,int side,int t,int strength){
    // A few asymmetric fans, alternating long and short leaves at the joints.
    static const int8_t sprays[][4]={
        {29,11,11,33},{18,19,32,-5},{34,23,21,-12},
        {27,-14,22,17},{12,30,33,9},{29,6,12,26},
        {27,-16,27,7},{11,29,27,15}
    };
    int u=x,v=y;
    for(int k=1;k<=5;k++){
        int swing=wave(t-k*10)*strength*k/240;
        int a=x+side*k*13+swing;
        int b=y+(side>0?-2*k:k*k)+wave(t-31)*k/57;
        line(u,v,a,b,10);
        if(k<3)line(u,v+1,a,b+1,15);
        if(k>1){
            const int8_t *tip=sprays[k-2+(side==1?4:0)];
            int angle=wave(t-k*18)*strength/48;
            for(int j=0;j<2;j++)
                blade(a,b,side*tip[j*2]+angle,tip[j*2+1]+angle/2,2,j?12:24);
            if(k==2||k==5)blade(a,b,side*8+angle,32-k,2,9);
        }
        u=a;v=b;
    }
}
static void breeze(int t){
    int force=season==3?4:season==2?3:2;
    int phase=air+t*5+season*19;
    bamboo_sprig(193,31,-1,phase,force);
    bamboo_sprig(28,57,1,phase+49,force);
    for(int i=0;i<force;i++){
        int j=(t+air+i*39)%140;
        int x=35+j/5+(i*47)%98+wave(j*3+41*i)/5;
        int y=37+j;
        if(i==2&&y>121)x-=y-121;
        blade(x,y,3+wave(j*8)/6,5,1,47+i*7);
    }
    // A leaf reaches the water, and the current pulls the rings apart.
    for(int i=0;i<3;i++){
        int f=(t+air+i*15)%49;
        int x=91+i*19-f/3,y=152-i*7;
        int r=1+f/3;
        if(f<39){
            int c=164-f;
            span(x-r,x-r/2,y,c);span(x+r/2,x+r,y,c);
            span(x-r/2,x+r/2,y+1+r/7,c);
            blade(x-4,y-1,8,1,1,65);
        }
    }
}
static void roof(int x,int y,int r,int h){
    for(int i=-r;i<=r;i++){
        int a=ia(i),lift=h*a*a*a/(r*r*r*3);
        int t=y-h+bound(a-r*2/3,0,r)*h*3/(r+1)-lift/3;
        int e=y-lift;
        line(x+i,t,x+i,e,16+((i+r)%3==0?19:4)+trem(3));
        speck(x+i,t,111);span(x+i,x+i,e,e%3?13:17);
        speck(x+i,e+1,7);speck(x+i,e+2,101);
    }
    for(int s=-1;s<=1;s+=2){
        int u=x+s*r;
        line(u-s*2,y-h/3+1,u+s*4,y-h/3-5,12);
        dot(x+s*r*2/3,y-h-2,1,10);
    }
}
static void hall(int x,int y,int w,int h,int lights){
    int r=w*3/4;
    ibox(x-r,y-h,2*r,h,17);
    for(int j=-r+2;j<r-2;j++){
        int beam=(j+r)%bound(w/3,5,24);
        if(beam<2)continue;
        int col=(j%3==0?196:202+roll(6));
        if(lights&&roll(20)&&!(season==1&&j<0))ibox(x+j,y-h+2,1,h-5,col);
        else ibox(x+j,y-h+3,1,h-5,45);
    }
    span(x-r,x+r,y-h/2,20);span(x-r-2,x+r+2,y-1,7);
    ibox(x-r-5,y,2*r+10,3,44);span(x-r-5,x+r+4,y,132);
    roof(x,y-h,w,w/3);
}
static void tower(int x,int y,int size,int lights){
    line(x,y,x,y-size*2-12,17);
    for(int j=0;j<3;j++){
        int r=size-j*3;
        hall(x,y,r,r/2,lights);
        y-=r*2/3;
    }
    dot(x,y-3,2,14);
}
static void bridge(int x,int y,int r,int h){
    for(int i=-r;i<=r;i++){
        int a=h-h*i*i/(r*r);
        int bottom=y-a,top=bottom-4;
        if(ia(i)>r-8)bottom=y;
        line(x+i,top,x+i,bottom,32+trem(5));speck(x+i,top-1,140);
        speck(x+i,top-5,35);if((r+i)%8==0)line(x+i,top-7,x+i,top,18);
        if(roll(2)){
            int b=y+a+1+trem(2);
            if(subject==0)b+=12;
            span(x+i-1,x+i+1,b,59);
        }
    }
}
// Old plum: one broad arc of dry ink, an open centre, then finer, angular
// shoots. Flowers share short spurs, with more open space towards the tips.
typedef struct { int16_t x,y,r; } joint;
static int px(int x){return x-wind/3;}
static int py(int y){return y+air%7-3;}
static void bough(const joint *p,int n){
    for(int i=1;i<n;i++){
        int x=px(p[i-1].x),y=py(p[i-1].y),a=px(p[i].x),b=py(p[i].y);
        int r=p[i-1].r,z=p[i].r;
        int dx=a-x,dy=b-y,len=ia(dx)+ia(dy)+1;
        stroke(x,y,a,b,r,z,18+roll(14));
        // Broken dry-brush streaks run along the grain, even round a bend.
        for(int j=-r;j<=r;j++){
            int u=dy*j/len,v=-dx*j/len,t=z*j/(r?r:1);
            int from=roll(6),to=6+roll(5);
            line(mixi(x,a,from,10)+u,y+dy*from/10+v,
                 mixi(x,a,to,10)+dy*t/len,mixi(y,b,to,10)-dx*t/len,roll(45)+6);
        }
        for(int j=0;j<len/4;j++){
            int t=roll(len),m=mixi(r,z,t,len),side=(roll(4)?1:-1);
            int u=x+dx*t/len+side*dy*m/len,v=y+dy*t/len-side*dx*m/len;
            if(roll(3)){
                int dx=trem(2),dy=trem(2),r=roll(m>3?3:2);
                dot(u+dx,v+dy,r,roll(14));
            }
            if(m>=3&&roll(3)==0)dot(u,v,1,75+roll(27));
        }
    }
}
static void blossom(int x,int y,int r,int angle){
    if(r<2){
        dot(x,y,2,39);dot(x,y-1,1,194);speck(x-1,y-2,203);return;
    }
    // Five rounded petals with a fine ink edge, a blush at the throat and
    // separate gold-tipped stamens. Trace outlines first, then wash them in.
    int deep=angle%8==0;
    for(int layer=0;layer<2;layer++)for(int j=0;j<5;j++){
        int a=angle+51*j,dx=wave(a)*r/59,dy=wave(a+64)*r/59;
        if((angle&3)==1)dy=dy*2/3;
        int radius=r-(r>2)-(j==0&&angle%2);
        int c=layer?(deep?201+j%3:238+j%4):72+j*4;
        dot(x+dx,y+dy,radius+1-layer,c);
    }
    dot(x,y,r-1,deep?192:197);dot(x,y,1,60);
    for(int j=0;j<5;j++){
        int a=angle+51*j+22;
        speck(x+wave(a)*r/64,y+wave(a+64)*r/64,j%2?192:55);
    }
    speck(x,y,205);
}
// End points give the long rhythm. The seed decides the kinks, the side
// of each flower and the order of opening, independently of the movement.
static void spray(int x,int y,int a,int b,int count,int open){
    x=px(x);y=py(y);a=px(a);b=py(b);
    int dx=a-x,dy=b-y,len=ia(dx)+ia(dy)+1;
    int bend=trem(10),u=x,v=y;
    for(int i=1;i<=6;i++){
        int e=bend*i*(6-i)/9;
        int m=x+dx*i/6+e*dy/len+trem(1),n=y+dy*i/6-e*dx/len+trem(1);
        line(u,v,m,n,21+i*4);
        if(i<=2&&len>52)line(u-1,v,m-1,n,23);
        if(i<5&&i%2){
            int sign=i==1?-1:1,h=6+roll(11);
            int fx=m+(dx+dy*sign)*h/len,fy=n+(dy-dx*sign)*h/len;
            line(m,n,fx,fy,51);
            if(i==3)line(fx,fy,fx+dx*7/len,fy+dy*7/len,53);
            if(i==3)blossom(fx,fy,1,1);
        }
        u=m;v=n;
    }
    for(int j=0;j<count;j++){
        int t=(j*74+roll(14))/count+10;
        int e=bend*t*(100-t)/2500;
        int m=x+dx*t/100+e*dy/len,n=y+dy*t/100-e*dx/len;
        int side=j%2?1:-1;
        int h=3+roll(7),rx=m+h*side*dy/len,ry=n-h*side*dx/len;
        line(m,n,rx,ry,28);
        int age=roll(7),size=2+(roll(9)/4),angle=roll(256);
        if(age<open){
            blossom(rx,ry,size,angle);
            if(age==1)blossom(rx+4*side,ry-4,1,angle);
        }
        else if(season!=4)blossom(rx,ry,1,angle);
    }
}
static uint32_t plum_seed;
static int plum_open;
// Trace the upward faces of the boughs with broken ridges of snow. Keep
// these strokes under the fine shoots and flowers.
static void rime(int x,int y,int a,int b,int height){
    int n=a-x;
    for(int j=0;j<=n;j++){
        int v=py(mixi(y,b,j,n)),u=px(x+j);
        int h=height+wave(j*11+x)/42+wave(j*49+air)/57;
        h=bound(h,0,bound(j<n-j?j:n-j,0,height+1));
        if(!h)continue;
        line(u,v-h,u,v,234);
        speck(u,v+1,229);
        if(j%7)speck(u,v-1,233);
        if(wave(j*29+x)>15)speck(u,v+2,226);
    }
}
static void snow_on_wood(void){
    wash(224,235,0x8695a5,0xfffffa);
    rime(46,127,65,112,2);
    rime(70,100,92,93,3);
    rime(88,94,110,88,4);
    rime(104,89,133,90,5);
    rime(132,89,158,99,4);
    rime(157,99,179,122,3);
    rime(110,151,135,161,2);
    rime(145,172,165,175,3);
    rime(164,175,188,168,4);
    rime(183,168,203,174,2);
}
static void plum(int s){
    static const joint trunk[]={{258,238,19},{227,216,16},{204,194,13},{211,176,11},
        {199,153,10},{193,136,8},{174,123,8},{158,103,7},{131,92,6},{108,90,5},
        {93,94,4},{73,99,3},{64,112,2},{48,124,1},{30,151,0}};
    static const joint lower[]={{209,179,8},{185,171,6},{166,178,5},{144,173,4},
        {132,160,3},{116,156,2},{95,140,1},{81,118,0}};
    static const joint rising[]={{196,146,4},{203,126,3},{217,107,2},{214,84,1},{204,61,0}};
    int open=season==4?2:s+1;
    bough(trunk,sizeof trunk/sizeof *trunk);
    bough(lower,sizeof lower/sizeof *lower);
    bough(rising,sizeof rising/sizeof *rising);
    snow_on_wood();
    spray(213,90,179,13,5,open);spray(197,52,119,19,5,open);
    spray(206,121,229,36,4,open);
    spray(135,96,69,33,5,open);spray(86,91,106,42,3,open);
    spray(68,106,26,73,3,open);spray(57,118,4,160,5,open);
    plum_seed=stroke_seed^0xb7842d2fu;
    plum_open=open;
    spray(114,155,84,112,4,open);spray(146,173,120,124,3,open);
    spray(161,176,188,141,3,open);spray(168,176,115,210,4,open);
}
// The load thickens gradually, tips over the bark, then breaks into pieces
// with different sideways drift. Time is in tenths of a second.
static void slip(int x,int y,int f){
    x=px(x);y=py(y);
    if(f<57){
        int h=bound((f-12)/8,0,4);
        if(h){
            int drop=bound(f-52,0,4);
            for(int i=-h-2;i<=h+2;i++){
                int top=y-h+i*i/10+drop;
                line(x+i,top,x+i,y+drop,234);speck(x+i,y+drop+1,228);
            }
        }
        return;
    }
    static const int8_t scatter[]={-4,1,-1,5,-2,3,-6};
    int j=f-57;
    for(int k=0;k<7;k++){
        int age=j-(k*5%7);
        if(age<0||age>28)continue;
        int u=x+scatter[k]*(j+6)/8+wave(9*j+k*38)/25;
        int v=y+4+age*age*(4+k%3)/21+age/2;
        int r=bound(3-(k%3)-age/8,0,3);
        dot(u,v,r,235);speck(u,v+r+1,228);
    }
}
static void petals(int t){
    int phase=air+3*t,windfall=(t+air%15+32)%94;
    // Repaint just three sprays. Their buds and bends keep the same seed.
    uint32_t saved=stroke_seed;
    stroke_seed=plum_seed;
    int open=plum_open;
    int drift=wave(phase)/15,flex=wave(phase+56)/22;
    int release=bound(5-ia(windfall-58),0,5);
    spray(44,131,8+drift,187+flex-release,5,open);
    spray(65,109,55+drift,171-flex-release,4,open);
    spray(177,126,138-drift,132+flex,3,open);
    stroke_seed=saved;
    slip(61,115,windfall);
    slip(143,93,(windfall+33)%94);
    slip(173,172,(windfall+65)%94);
    // Small drifting grains behind a few larger, tumbling petals.
    for(int i=0;i<29;i++){
        int f=(t*(i%3+2)/2+air+i*47)%249;
        int x=(i*73+air+wave(f*2+i*39)/6+255-f/6)%250-5;
        int y=f-5;
        if(i%5==0)dot(x,y,1,235);
        else speck(x,y,234);
    }
    int n=season==4?9:season+3;
    for(int i=0;i<n;i++){
        int f=(t+air+47*i)%152;
        int x=20+((i*67+air)%202)-f/4+wave(f*3+i*29)/7;
        int y=53+f+i*23%64;
        int c=i%3?238:202;
        span(x-1,x+1,y,c);speck(x,y-1,c);
        speck(x+wave(f*8)/36,y+1,193);
    }
}
static void reeds(int right,int count){
    for(int j=0;j<count;j++){
        int a=right?239-roll(62):roll(62),b=226+roll(20);
        int dx=trem(26)+(right?-15:15),dy=22+roll(50),c=roll(57);
        int end=b-dy,x=a;
        for(int j=1;j<=dy;j++){
            int u=a+dx*j*j/(dy*dy);
            line(x,b-j+1,u,b-j,c);x=u;
        }
        if(!roll(4))stroke(x,end,x+dx/4,end-6,1,0,69);
        int bend=trem(35);
        stroke(a,b,a+bend/3,b-19,1,1,c);
        stroke(a+bend/3,b-19,a+bend,b-25-roll(10),1,0,c);
    }
}
// White carving on cinnabar. The two 16 x 16 matrices read 流觞, top down.
// y=193..231 is wholly outside the panel crop [48,192), even when mirrored.
static void stamp(void){
    for(int y=0;y<LS_SEAL_H;y++)for(int x=0;x<LS_SEAL_W;x++){
        unsigned a=ls_seal_pixel(x,y);
        if(a)speck(LS_SEAL_X+x,LS_SEAL_Y+y,220+a);
    }
}
// Windward faces of canvas catch the sunset. The ropes, feet and the base
// of the gate all end on one continuous terrace, with the fence in front.
static void tent(int x,int y,int r,int ink){
    int h=r*4/5,peak=x+r/5;
    for(int j=0;j<r/3;j++)span(x-r+2*j,x+r+8-j*2,y+j,ink+7);
    for(int i=-r;i<=r;i++){
        int a=x+i,dx=a-peak,top=y-h+ia(dx)*h/(dx<0?r+r/5:r-r/5);
        int col=ink+(dx>0?99:59)+i/4+trem(3);
        line(a,top,a,y,col);
        speck(a,top,ink+26);
        if(ia(dx)<r/4)line(a,y-r/2+ia(dx)*2,a,y,ink);
        speck(a,y,ink+12);
    }
    line(peak,y-h-2,x+r/2,y,ink+48);
    for(int s=-1;s<=1;s+=2)line(peak,y-h,x+s*(r+4),y+1,ink+34);
    line(peak,y-h-3,peak,y-h,ink);
}
static void fence(int x,int b,int y,int h,int c){
    for(int a=x;a<=b;a+=3){
        int v=y+(a-x)/16,m=v-h+trem(1);
        line(a,m,a,v,c);line(a+1,m+1,a+1,v,c+15);
        speck(a,m-1,c);
    }
    for(int j=2;j<h;j+=5)line(x,y-j,b,y-j+(b-x)/16,c+4);
}
static void post(int x,int y,int h){
    line(x,y,x,y-h,7);line(x+1,y,x+1,y-h+1,50);
    dot(x,y-h,1,6);
}
static void camp(void){
    for(int x=0;x<240;x++){
        int ground=139+wave(x+air)/20+wave(4*x)/34+x/26;
        for(int y=ground;y<240;y++)
            speck(x,y,bound(131-(y-ground)+wave(y*6+x/3)/8+trem(5),18,150));
    }
    for(int j=0;j<210;j++){
        int u=roll(240),v=149+roll(86);
        int width=roll(21);
        span(u,u+width,v,198-v/2+trem(20));
    }
    int u=wind/3;
    fence(0,164,149,5,58);
    tent(7,152,14,38);tent(122,155,16,43);tent(156,153,12,45);
    tent(188,156,16,46);tent(217,158,12,52);
    post(126,159,49);post(194,163,34);
    tent(92,165,25,22);tent(150,170,22,19);tent(193,172,27,25);
    // Open-sided timber lookout with cross braces and a platform.
    int x=47+u;
    for(int s=-1;s<=1;s+=2){
        int a=x+s*10;
        ibox(a-1,119,3,56,13);
        line(a,145,x-s*10,171,14);line(a,168,x-s*10,145,14);
        line(a,145,x+s*16,140,10);
    }
    ibox(x-17,140,35,4,13);ibox(x-13,134,27,6,29);
    for(int j=-12;j<=12;j+=4)ibox(x+j,131,2,9,9);
    span(x-15,x+15,131,7);
    roof(x,121,19,9);
    post(x,112,25);
    fence(0,95,173,12,15);fence(126,239,175,12,22);
    post(96,180,21);post(126,182,21);
    line(93,161,129,163,15);line(93,162,129,164,32);
    for(int j=0;j<6;j++){
        int a=97+j*5;
        line(a,163,a,167+j%2,192);
    }
    // A winding track through the gateway.
    for(int j=0;j<65;j++){
        int a=111+j/3+wave(j*3)/4,w=5+j/3;
        int left=a-w+trem(2),right=a+w+trem(2);
        span(left,right,180+j,119-j+trem(8));
    }
    bank(1,114,239,44,13);bank(0,100,239,22,25);
}
static void banner(int x,int y,int w,int phase){
    for(int j=0;j<w;j++){
        int a=x+j+1,v=y+(wave(phase-6*j)*(5+j)/425)+j/9;
        int h=(w-j/2)/2+1;
        line(a,v,a,v+h,194+wave(phase-6*j)/32);
        speck(a,v,192);speck(a,v+h,192);
        if(j==2||j==3)line(a,v+1,a,v+h-1,203);
        if(j>w/2){
            int tail=v-2+wave(phase-j*9)/28;
            line(a,tail,a+1,tail,192);
        }
    }
}
// Guangling. A cleft between two walls of rock, under a bank of torn cloud.
// The same wind drives the rain, bent pine and foam back up the river.
static const int squall[]={0,1,2,4,1};
static void thunderheads(int s){
    int lift=season==4?18:0;
    for(int x=0;x<240;x++){
        int edge=48+s*7-lift-x/13+wave(2*x+air)/8+wave(x*6+wind)/16;
        for(int y=0;y<level;y++){
            int v=y-edge,fold=y+x/11+wave(2*x+17*y/3+air)/17;
            int light=bound(51+v*3,23,158);
            light+=wave(fold*9+air)/6+wave(fold*22+x/5)/12+wave(fold*33-x/3)/19;
            light+=bound(50-ia(v-19)*2,0,39)+lift;
            speck(x,y,bound(light,6,185));
        }
    }
    for(int i=0;i<94;i++){
        int x=roll(280),y=roll(51)+s*5-lift;
        int n=12+roll(66);
        line(x,y,x-n,y+n/12,25+roll(55));
    }
    veil(101,85,65,47,28);
    ridge(138,33,118,176,124+wind,67,1);
    ridge(149,74,71,149,233,79,2);
    ridge(134,58,83,155,64,47,2);
    ridge(154,102,43,138,26,58,3);
    // Slanted veils of spray across successive planes of rock.
    for(int i=0;i<38;i++){
        int a=roll(340),w=3+roll(26);
        for(int y=24;y<level;y++){
            int x=a-y*4/5;
            for(int j=0;j<w;j++)if((unsigned)(x+j)<240){
                uint8_t *at=paper+y*240+x+j;
                *at=mixi(*at,137,bound(3+wave(j*123/w)/10,0,9),64);
            }
        }
    }
}
// Splintered strata. Parallel fissures cut through the brow of the cliff.
static void crag(int x,int y,int w,int h,int slant,int ink,int mist){
    int k=roll(256),foot=y+h;
    for(int i=0;i<w;i++){
        int u=i*256/w;
        int v=y+(256-u)*h/1536+wave(i*7+k)/17+wave(i*22+k)/41+trem(1);
        int facet=wave(i*8+k)/8+wave(i*23+k)/12+trem(4);
        int a=x+i+(v-y)*slant/h;
        int cut=roll(10);
        for(int j=v;j<=foot;j++){
            int q=j-v,b=x+i+(j-y)*slant/h;
            int c=ink+facet+wave(j*2+i*9+k)/10;
            if(q<cut)c+=14+q;
            if(i<4)c+=15;
            if(mist)c+=mist*q*q/(h*h);
            speck(b,j,bound(c,2,146));
        }
        if(roll(3)==0){
            int dy=roll(h/2);
            line(a,v,a+dy*slant/h,v+dy,ink+19+roll(15));
        }
    }
}
static const uint8_t sprays[][3]={
    {153,66,20},{138,70,14},{164,72,11},{131,88,18},
    {114,93,12},{153,90,11},{193,80,13},{180,83,11},{164,107,13},{151,110,11}
};
static void cliff_pine(void){
    static const joint tree[]={{213,140,7},{191,120,5},{185,100,4},{161,93,4},
        {167,83,3},{157,71,2},{145,68,1},{134,71,0}};
    static const joint arm[]={{162,93,3},{137,97,2},{123,91,1},{110,94,0}};
    static const joint high[]={{185,101,2},{194,86,1},{184,82,0}};
    static const joint low[]={{195,123,2},{178,116,1},{171,108,1},{152,111,0}};
    bough(tree,8);bough(arm,4);bough(high,3);bough(low,4);
    for(int i=0;i<10;i++){
        int x=px(sprays[i][0]),y=py(sprays[i][1]),r=sprays[i][2];
        stroke(x+4,y+6,x-r/2,y,1,0,5);
        for(int j=0;j<46;j++){
            int u=trem(r/2),v=y+trem(2)+ia(u)/4;
            int a=x+u;
            line(a,v,a-3-roll(6),v-2,5+ia(u)%8);
        }
    }
}
static void cliffs(int s){
    wash(248,255,0x506379,0xffffed);
    level=147;
    thunderheads(s);
    lake(112,27,diffuse_water,0);
    crag(-18,26,50,133,-13,23,55);
    crag(18,49,29,111,-10,31,48);
    crag(-10,69,38,100,-7,9,40);
    crag(42,104,16,49,-6,38,55);
    // Dark folds of water beneath the moving, broken ridges of white.
    for(int j=0;j<8;j++)for(int x=0;x<165;x++){
        int u=5*x+72*j+air+wave(3*x+41*j)/2,v=149+j*13+wave(u)/(23-j*2)+wave(15*x+j*44)/32;
        for(int n=0;n<6+j;n++){
            int c=88-j*8+n*3+wave(u)/6+trem(6);
            speck(x,v+n,n<2?c+30:c);
        }
        if(wave(u)<-29)speck(x,v-1,126+trem(18));
    }
    crag(209,107,75,156,-21,21,0);
    crag(158,126,70,145,13,22,0);
    crag(131,122,96,127,35,13,0);
    crag(163,144,43,110,28,7,0);
    crag(131,180,49,80,20,21,0);
    crag(91,206,60,68,-21,16,0);
    crag(106,217,100,58,13,7,0);
    stroke(131,143,204,133,2,5,7);
    stroke(150,136,233,123,1,6,15);
    for(int i=0;i<200;i++){
        int x=132+roll(110),y=142-(x-132)/5+trem(3);
        int r=roll(3);
        dot(x,y,r,6+roll(24));
    }
    cliff_pine();
}
static void storm(int t){
    int s=squall[season],gust=wave(t*5+air)/23;
    // A brief fork of distant lightning at the height of the storm.
    // Only the filament lights up. No palette or screen flash.
    if(season==3 && t%97<6){
        static const uint8_t path[][2]={{117,19},{109,30},{110,36},{94,49},
            {99,47},{84,64},{89,63},{74,83},{74,87},{64,101}};
        int c=255-t%97;
        for(int j=1;j<10;j++){
            line(path[j-1][0],path[j-1][1],path[j][0],path[j][1],c);
            if(j<5)line(path[j-1][0]+1,path[j-1][1],path[j][0]+1,path[j][1],c-2);
        }
        line(89,63,95,71,c-1);line(95,71,94,77,c-1);line(94,77,100,84,c-2);
    }
    for(int i=0;i<10;i++){
        int x=px(sprays[i][0]),y=py(sprays[i][1]),r=sprays[i][2];
        int lift=wave(t*9+x*2)*(s+3)/104;
        for(int j=0;j<7;j++){
            int a=x-(j*13%r),b=y+(j*7%5)-1;
            line(a,b,a-5-j-gust,b-1-lift+j%3,6+j*2);
        }
    }
    // Breaking crests and windblown spindrift at the foot of the rock.
    for(int i=0;i<16;i++){
        int row=i%8,u=(i*59+t*(2+row/3)+air)%149-16;
        int y=149+13*row;
        for(int j=0;j<17;j++){
            int x=u+j,v=y+wave(5*x+72*row+air+wave(3*x+41*row)/2)/(23-row*2)+wave(x*15+row*44)/32;
            if(x>131-row*3)continue;
            speck(x,v-1,166-j*3);
            if(j<8)speck(x,v,131+j*3);
        }
    }
    int surge_phase=(t+8)%32;
    for(int i=0;i<74;i++){
        int f=(surge_phase+i%9)%32,h=14+s*5+i*11%23;
        int x=142-f*(7+i*3%17)/13-i%7;
        int y=181-(h*f*(32-f))/256+i%8;
        line(x,y,x-1-i%5,y+(f-16)/4,184-i%54);
    }
    // Foreground rain travels continuously in world space, with long
    // wind-aligned near strokes and a finer curtain in the distance.
    int drops=season==4?48:78+s*18;
    for(int i=0;i<drops;i++){
        int speed=8+i*7%10,dx=speed*(7+s)/12;
        int x=(i*103+air+288-(t%288)*dx%288)%288-24;
        int y=(i*71+i*i*13+(t%291)*speed)%291-24;
        int n=speed+s+gust;
        for(int j=0;j<n;j++){
            int u=x-dx*j/speed,v=y+j;
            if((unsigned)u>=240||(unsigned)v>=240)continue;
            int c=paper[v*240+(flipped?239-u:u)];
            int strength=(35+(speed-8)*6)*(n+j)/(n*2);
            speck(u,v,bound(c+strength,16,191));
        }
    }
}
// A mountain temple seen through successive curtains of mist.
static void temple(int s){
    int x=149+wind,base=140;
    sky(47+6*season,179);
    ridge(133,95,99,178,24,99,2);
    ridge(162,86,70,168,222,75,2);
    level=207;
    ridge(179,54,46,180,x,135,1);
    int y=base;
    for(int j=0;j<5;j++){
        int r=22-j*2;
        hall(x,y,r,11-j/2,j<=s||j==4);
        y-=16-j;
    }
    line(x,y,x,y-18,20);
    for(int i=0;i<4;i++)span(x-3+i,x+3-i,y-5-3*i,23);
    dot(x,y-18,1,204);
    hall(x-32,148,26,12,1);hall(x+27,151,34,15,s>1);
    for(int i=0;i<23;i++){
        int a=70+roll(165),d=ia(a-x);
        pine(a,159+roll(8),13+roll(9)+d/6,trem(4),32+roll(32));
    }
    for(int i=0;i<18;i++)veil(roll(240),177+trem(11),65+roll(50),12+roll(16),47);
    level=239;
    ridge(230,48,107,166,129,158,1);
    ridge(240,69,35,145,224,104,1);
    ridge(240,74,16,97,10,122,1);
    pine(14,212,119,37,6);pine(213,214,62,-12,15);
    bank(0,85,239,44,11);bank(1,93,239,36,22);
    flock(68,84-s*4,3,1,52);
}
// A road narrows towards a rammed-earth gate, then disappears in the pass.
static void westward(int s){
    int x=150+wind,y=146;
    sky(98-6*season,185);
    ridge(119,61,127,179,70,143,1);
    ridge(143,58,95,162,216,95,2);
    for(int i=0;i<240;i++){
        int h=134+wave(i+air)/9+wave(i*2)/12;
        line(i,h,i,239,145+trem(3));
        for(int j=0;j<4;j++){
            int a=156+23*j+wave(i*2+j*125)/6+wave(i+j*107)/10;
            line(i,a,i,239,130-j*22+trem(3));
        }
        int r=ia(i-x),b=y-r/20;
        if(r>72)continue;
        int top=b-13+r/8;
        span(i,i,top-1,148);
        line(i,top,i,b,68+roll(11));
        if(i%5<3)line(i,top-2,i,top,65);
    }
    for(int j=0;j<27;j++){
        int r=20+j/5;
        span(x-r,x+r,y-27+j,76+trem(6));
        span(x+11,x+r,y-27+j,48+trem(4));
        if(j%5==1)span(x-r,x+11,y-27+j,93);
    }
    hall(x,y-30,20,10,0);
    ibox(x-24,y-30,49,4,61);
    for(int i=-23;i<=21;i+=6)ibox(x+i,y-34,4,5,58);
    dot(x-3,y-10,6,23);ibox(x-9,y-10,13,10,23);
    for(int j=0;j<94;j++){
        int r=2+j*j/185,a=x-3-j*3/4+(wave(j*3+60)-56)*j/210;
        span(a-r,a+r,y+j,161-j/6+trem(4));
        span(a+r,a+r+roll(10),y+j,123-j/4);
        if(j%4==1)span(a+trem(r),a+r+3,y+j,141-j/9);
    }
    for(int j=0;j<580;j++){
        int i=roll(240),b=150+roll(90);
        span(i,i+roll(5),b,paper[240*b+i]-roll(18));
    }
    // The last willow at the edge of the oasis.
    stroke(14,205,36,118,8,4,18);stroke(36,118,20,80,4,1,23);
    for(int j=0;j<11;j++){
        int a=12+roll(74),b=64+roll(51);
        int fork=(a+30)/2;stroke(33,113,fork,b+4,1,1,25);stroke(fork,b+4,a,b-6,1,0,28);
        for(int k=0;k<6;k++){
            int u=a+trem(7),v=b-6+trem(4),n=18+roll(39);
            for(int l=0;l<n;l++)if(roll(8))speck(u+l/6+wave(4*l)/27,v+l,225+roll(18));
        }
    }
    bank(0,76,239,50,30);bank(1,82,239,40,46);
    flock(95,58+s*4,4,1,45);
}
static void spring(int s){
    sky(131+season*4,188);
    ridge(133,63,106,183,191,96,1);ridge(142,64,74,167,29,75,2);
    lake(162,81,diffuse_water,0);
    bank(0,86,161,21,59);bank(1,109,159,20,63);
    bridge(111+wind/2,168,65,24);
    hall(196,146,30,14,0);
    // White flower clusters light up along the tips of the old trees.
    for(int j=0;j<15;j++){
        int x=j<10?roll(66):177+roll(63),y=(j<10?153:155)+trem(2);
        int h=16+roll(38)+(j==0?42:0),lean=trem(10);
        stroke(x,y,x+lean,y-h,2,0,21);
        for(int i=0;i<7;i++){
            int a=x+lean+trem(21),b=y-h+trem(12);
            line(x+lean/2,y-h/2,a,b,35);
            for(int n=0;n<16;n++){
                int u=a+trem(9),v=b+trem(6);
                dot(u,v,1+roll(3),roll(10)<4+s?165+roll(27):230+roll(18));
                if(roll(9)==0)dot(u,v,1,201+roll(8));
            }
        }
    }
    bank(0,73,162,11,51);bank(1,72,161,10,48);
    skiff(62+season*24,190,15,0,0);
    bank(0,119,239,38,25);bank(1,91,237,42,21);
    reeds(1,16);reeds(0,26);
    flock(120+wind,75,3,1,48);
}
static void drifting(int t){
    if(subject==11){
        for(int i=0;i<8;i++){
            int x=149+wind+(i<4?-1:1)*(3+i%4);
            int y=134-i%4*15;
            if(i%4>season)continue;
            speck(x,y,203+wave(3*t+47*i)/14);
        }
    }else if(subject==12){
        for(int i=0;i<16;i++){
            int x=(2*t+air+37*i)%270-24,y=151+(i*31)%59+wave(3*t+79*i)/25;
            span(x,x+3+i%8,y,149+wave(2*t+i*53)/5);
        }
    }else{
        for(int i=0;i<24;i++){
            int u=t+air+51*i,x=(u+13*i)%275-14+wave(4*u)/6,y=(u*2/3+79*i)%211;
            int c=i%5?190:209;
            speck(x,y,c);speck(x+1,y+wave(7*u)/46,c);speck(x,y+1,c);
        }
    }
}
// A flat stone approach above a ragged waterline. The near edge continues
// beneath the end of the deck even when the seed shifts the span.
static void landing(int right,int tip,int top,int base,int ink){
    int reach=right?240-tip:tip+1;
    for(int i=0;i<reach;i++){
        int x=right?239-i:i,d=reach-1-i;
        int lip=top+bound(5-d,0,5)-bound((d-22)/8,0,5);
        int foot=base+wave(x*8+air)/39+wave(x*19)/55;
        int ledge=ink+roll(9);
        for(int y=lip;y<=foot;y++){
            int c=ledge+trem(4)-(y-lip)/2;
            speck(x,y,y==lip?ink+47:y==lip+1?ink+23:c);
        }
        if(!(i%4))span(x-2,x+4,foot+2+roll(3),ink+22);
    }
    for(int i=0;i<reach/2;i++){
        int u=roll(reach),x=right?239-u:u;
        int y=base-1+trem(2);
        int r=1+roll(3);
        dot(x,y-r,r,ink+roll(14));span(x-r,x,y-r-1,ink+27);
    }
}
static void garden(int k,int s){
    int centre=87+wind/4,r=52,deck=164;
    int west=centre-r,east=centre+r;
    sky(105+7*k,177);
    ridge(123,79,100,171,161,90,2);ridge(146,68,63,153,33,88,2);
    lake(151,84,0,0);
    landing(0,west+10,deck,175,21);
    landing(1,east-10,deck,174,28);
    pine(210,160,98,-12,26);pine(180,152,54,0,35);
    hall(178,161,32,14,0);
    pine(13,165,67,9,22);
    bridge(centre,deck+4,r,18+s);
    // Blocks of the abutments and the short path to the hall.
    for(int side=-1;side<=1;side+=2){
        int x=centre+side*r;
        span(x-10,x+10,deck,107);
        for(int j=1;j<7;j++){
            span(x-7-j/2,x+7+j/2,deck+j,30+j%3*8);
            if(j%3==1)speck(x+(j==1?-3:3),deck+j,15);
        }
    }
    for(int j=0;j<26;j++){
        int x=j%2?4+roll(21):209+roll(31);
        dot(x,159+trem(4),2+roll(6),18+roll(25));
    }
    if(k)skiff(47+27*k,188,11,0,0);
    bank(0,120,239,32,12);
    for(int j=0;j<31;j++){
        int x=24+roll(44);
        blade(x,230,trem(26),-12-roll(20),1+roll(2),8+roll(25));
    }
    flock(65+wind,85-s*4,4,1,38);
}
// One continuous drop from a cleft to the pool. The bright moving threads
// and the wet stone beneath use the same lip, taper and point of impact.
static int falls_x(void){return 67+wind/2;}
static int falls_y(void){return 86-(season==4?4:season*5)+air%7-3;}
static int falls_width(void){return 4+(season==4?1:season*2)-(season>=2&&season<4);}
static int jet(int j,int h){return falls_x()+j*(2*h-j)*8/(h*h);}
static void stream_stone(int x,int y,int r,int h,int shade){
    int tilt=trem(3),v=roll(128),edge=r*2/3;
    for(int dx=-r;dx<=r;dx++){
        int cut=bound(ia(dx)-edge,0,r);
        int height=bound(h-h*cut/(r-edge)+dx*tilt/r+wave(dx*8+v)/24+trem(1),1,h+2);
        int c=shade+wave(dx*7+v)/8+trem(4)+(dx>r/5?8:0);
        for(int j=0;j<height;j++){
            int glaze=j>=height-2?25:0;
            speck(x+dx,y-j,bound(c+j+glaze,5,140));
        }
    }
    span(x-r-1,x+r,y+1,shade+14);
    for(int i=0;i<r;i++){
        int a=x+trem(r);
        span(a,a+roll(6),y+2+roll(3),shade+52+roll(26));
    }
}
static void waterfall(int s){
    int x=falls_x(),lip=falls_y(),r=falls_width(),h=level-lip;
    sky(116+6*season,178);
    ridge(131,87,96,165,147,86,2);
    ridge(147,85+s*5,49,126,47,88,2);
    ridge(154,88,29,114,217,78,3);
    // The ledge always backs the upper edge of the fall. The two shoulders
    // hide the ends of the feeder and leave just the notch in view.
    crag(x-r-18,lip-18,2*r+37,h+18,5,61,51);
    for(int i=0;i<100;i++){
        int a=x-r-13+roll(27+2*r);
        int b=lip-15+wave(8*a+air)/19+trem(2);
        dot(a,b,1+roll(3),46+roll(34));
    }
    for(int i=0;i<9;i++){
        int a=x+(8-i)*(8-i)/4;
        int w=2+(r-2)*i/8;
        span(a-w,a+w,lip-8+i,146+roll(33));
    }
    crag(-13,lip-28,60,h+28,-9,27,58);
    crag(x-r-29,lip-11,31,h+11,2,32,46);
    crag(x+r-1,lip-12,22,h+12,11,39,66);
    crag(194,100,56,level-100,-6,26,50);
    lake(122,50,diffuse_water,0);
    for(int j=0;j<=h;j++){
        int a=jet(j,h),w=r+r*j*j/(h*h*2);
        for(int i=-w;i<=w;i++){
            int d=i*r/w;
            int v=159+wave(d*77+air+j/3)/4+wave(5*j+32*d)/11+trem(5);
            if(ia(i)==w)v-=40;
            if(ia(i)*2<w)v+=16;
            speck(a+i,lip+j,bound(v,73,191));
        }
        if(roll(3)==0)speck(a+w+1+roll(3),lip+j,135);
    }
    int pool=jet(h,h);
    veil(pool,level-3,46+3*s,20+s,51);
    for(int i=0;i<128+32*s;i++){
        int a=pool+trem(12+r)+trem(9);
        int b=level+trem(4)+trem(4);
        dot(a,b,roll(3),144+roll(48));
    }
    // Broken, horizontal glints spread downriver. None can reach the sky.
    for(int j=0;j<195;j++){
        int depth=roll(83),y=level+4+depth;
        int a=pool+depth+wave(depth*4)/4+trem(24+depth/2);
        span(a,a+roll(4+depth/9),y,138-depth/2+roll(44));
    }
    stream_stone(15,level+4,27,16,27);
    stream_stone(35,level+6,16,8,46);
    stream_stone(222,level+7,49,19,22);
    pine(214,level-5,67,-17,15);
    stream_stone(179,level+10,21,9,33);
    stream_stone(159,level+12,9,5,45);
    stream_stone(9,212,42,22,23);
    stream_stone(55,216,24,12,35);
    stream_stone(83,219,10,5,30);
    stream_stone(215,245,50,38,13);
    stream_stone(163,242,27,12,27);
    flock(124+wind/2,74-s*3,3,1,12);
}
static void running_water(int t){
    int lip=falls_y(),h=level-lip,r=falls_width(),pool=jet(h,h);
    // Dark gaps let successive white threads read at 10 fps on RGB565.
    for(int i=0;i<r;i++){
        int offset=(t*5+i*19+air)%h;
        int dx=i*2-r+1;
        for(int n=0;n<14;n++){
            int j=(offset+n)%h;
            int a=jet(j,h)+dx+dx*j*j/(h*h*2);
            int c=n<4?127:n<8?150:191;
            speck(a,lip+j,c);
            if(n>=9)speck(a+1,lip+j,188);
        }
    }
    for(int i=0;i<28;i++){
        int phase=(t*2+i*11+air)%23;
        int d=(i*17+air)%29-14;
        int a=pool+d+d*phase/25;
        int b=level+3-phase*(22-phase)/(10+i%7);
        dot(a,b,i%3==0?1:0,191);speck(a+1,b,170);
    }
    for(int i=0;i<18;i++){
        int d=(2*t+air+23*i)%78;
        int a=pool+d+wave(d*4)/4+(i*47%43)-21;
        if(d>6&&d<64)span(a,a+3+i%5,level+5+d,182-d/2);
    }
}
// Close to the surface, the sky is only seen in reflection. The flower
// has its own ink ramp, independent of both the water and the leaf washes.
static void lotus_leaf(int x,int y,int w,int h,int lean,int ink){
    int cx=x+w/6,cy=y-h/6;
    for(int u=-w;u<=w;u++){
        int rim=h;
        while(rim*rim*w*w+u*u*h*h>w*w*h*h)rim--;
        int k=wave(u*4+air)/20+wave(u*11)/36;
        int top=y+u*lean/64-rim+k,foot=top+2*rim-k+wave(u*7)/22;
        int shade=ink+wave(u*3)/10+wave(u*11)/23;
        for(int v=top;v<=foot;v++){
            if(v<cy&&ia(u-w/6-(cy-v))<(cy-v)/6)continue;
            int d=shade+(cy-v)*12/h+wave(v*2+u)/13+trem(3);
            if(v==top)d+=18;
            if(foot-v<2)d-=8;
            speck(x+u,v,bound(d,1,70));
        }
    }
    for(int j=0;j<15;j++){
        int a=j*17+wind,dx=wave(a)*w/72,dy=wave(a+64)*h/75+dx*lean/64;
        int px=mixi(cx,x+dx,5,9),py=mixi(cy,y+dy,5,9)+trem(3);
        int c=ink+8+trem(4);
        line(cx,cy,px,py,c);
        line(px,py,x+dx,y+dy,c-3);
        for(int i=0;i<4;i++){
            int u=mixi(px,x+dx,i,4),v=mixi(py,y+dy,i,4);
            line(u,v,u+dx/10+trem(4),v+dy/7+trem(3),c-4);
        }
    }
    dot(cx,cy,2,ink+13);
    for(int j=0;j<5;j++){
        int px=cx+trem(w/2),py=cy+trem(h/3);
        int r=j<2?2:1;
        dot(px,py+1,r,ink-4);dot(px,py,r,ink+19);
        speck(px,py-1,217);speck(px+1,py,66);
    }
}
// A petal is painted from its base to a pointed tip. A curved centre
// rib pulls the thin streaks of carmine along with the fold.
static void lotus_petal(int x,int y,int dx,int dy,int width,int curl,int tint){
    int d=dx*dx+dy*dy;
    int len=ia(dx)+ia(dy);
    len-=((ia(dx)<ia(dy)?ia(dx):ia(dy))*9)/16;
    for(int v=(dy<0?dy:0)-width;v<=(dy>0?dy:0)+width;v++)
    for(int u=(dx<0?dx:0)-width;u<=(dx>0?dx:0)+width;u++){
        int t=(u*dx+v*dy)*64/d;
        if((unsigned)t>64)continue;
        int arc=t*(64-t);
        int w=width*(arc+115)*(83-t)/3456;
        int a=(v*dx-u*dy)*16/len-curl*arc/64;
        if(ia(a)>w)continue;
        int c=tint+(a*6)/(w+1)-t*t*t/14200+arc/490;
        if(ia(a)+12>=w)c-=5;
        if(a>-6&&a<6)c+=3;
        if(t>15&&(a+1280)%41<6)c-=3;
        speck(x+u,y+v,bound(c+trem(1),192,220));
    }
}
static void lotus_stem(int x,int y,int bend){
    for(int j=0;j+y<242;j++){
        int u=x+j*bend/128+j*(155-j)/900;
        span(u-1,u+1,j+y,13);
        speck(u-1,j+y,44+trem(6));
        if(!roll(5))speck(u+2,j+y,9);
    }
}
static void lotus_flower(int x,int y,int opening){
    for(int j=-2;j<=2;j++)
        lotus_petal(x,y,j*(14+opening)+trem(4),-48+ia(j)*6+trem(4),12,-j*2,210+trem(2));
    for(int sign=-1;sign<=1;sign+=2){
        lotus_petal(x,y,sign*(47+opening),-15+trem(5),8,-6*sign,214);
        lotus_petal(x,y,sign*18,-40+trem(4),12,-4*sign,216);
    }
    oval(x,y-16,12,5,228);
    for(int j=0;j<39;j++){
        int px=x+trem(14),py=y-16-roll(7);
        line(x+(px-x)*2/3,y-8,px,py,226+roll(8));
        speck(px,py,234+roll(6));
    }
    for(int sign=-1;sign<=1;sign+=2){
        lotus_petal(x,y,sign*37,2+trem(4),7,3*sign,211);
        lotus_petal(x,y+2,sign*31,-23+trem(5),10,3*sign,214);
    }
    lotus_petal(x,y+5,-18,-13,8,-2,212);
    lotus_petal(x-1,y+5,10,-18,9,4,217);
}
static void evening_lotus(int s){
    wash(0,32,0x061927,0x104455);
    wash(33,71,0x19505b,0x77a397);
    wash(72,104,0x10233c,0x244568);
    wash(105,144,0x294967,0x708a9c);
    wash(145,162,0x728b9e,0xb8a2a2);
    wash(163,178,0xbca09c,0xf39560);
    wash(179,191,0xf79961,0xffd587);
    wash(192,204,0x812953,0xd67d99);
    wash(205,220,0xdc8da6,0xfff9f4);
    wash(224,239,0x962f12,0xffdf94);
    for(int j=0;j<240;j++){
        int mid=78+wind+wave(4*j+air)/7+wave(17*j)/6;
        int shine=38+s*5;
        int base=122-(s==4?11:0)-ia(j-shine)*3/10+wave(j*3)/10+trem(4);
        for(int u=0;u<240;u++){
            int a=bound(76-ia(u-mid)*9/10-ia(j-shine)*4/5,0,76);
            speck(u,j,bound(base+a+wave(j*25+u/4)/10+trem(2),79,188));
        }
    }
    for(int j=0;j<1300;j++){
        int u=roll(240),v=roll(240);
        int c=paper[v*240+u]+trem(17);
        span(u,u+roll(22),v,bound(c,79,190));
    }
    for(int j=0;j<31;j++){
        int a=roll(250)-5,b=roll(32);
        if(ia(a-80)>43)oval(a,b,5+roll(17),1+roll(3),94+roll(20));
    }
    int x=159+wind/2-s*2,y=125+wave(s*60)/10;
    lotus_leaf(238,48,55,13,-8,37);
    lotus_leaf(-16,95,43,12,4,29);
    lotus_stem(x,y,-21);
    lotus_leaf(209,156,61,23,-13,31);
    lotus_stem(38,145,34);
    lotus_petal(38,147,6,-34,7,-1,208);
    lotus_petal(38,147,10,-26,6,1,213);
    line(37,148,32,138,32);line(38,147,46,140,38);
    lotus_flower(x,y,s);
    lotus_leaf(25,198,83,33,15,28);
    lotus_leaf(198,228,103,46,-13,21);
    lotus_leaf(-10,262,101,42,-14,11);
}
static void lotus_flight(int t){
    // Four wings flicker over the strip of gilded water.
    int x=77+wave(t*2+air)/3,y=85+wave(t*3)/7+wave(t*7)/20;
    int bow=wave(t*33)/12;
    for(int sign=-1;sign<=1;sign+=2){
        int dx=sign*12;
        line(x,y,x+dx,y-8+bow,219);
        line(x+dx,y-8+bow,x+dx/2,y-2+bow/2,187);
        line(x,y,x+dx,y+2+bow,215);
        line(x+dx,y+2+bow,x+dx/2,y+3+bow/2,188);
    }
    line(x,y,x-10,y+14,193);line(x-1,y,x-10,y+12,225);
    dot(x,y,2,193);dot(x+1,y-2,1,7);speck(x+1,y-3,238);
    for(int i=0;i<22;i++){
        int f=air+i*63+t*4,a=79+wind/2+wave(f)/3;
        int v=31+i*5+wave(f+16)/48;
        int b=a+4+wave(f+48)/19;
        for(int u=a;u<=b;u++){
            int base=scene_pixel(u,v);
            if(base>84&&base<192)speck(u,v,(v>91?151:175)+wave(f+100)/6);
        }
    }
}
// Three worn courses of stone. The bronze bowl is anchored in the
// top course, sparks and flame share the same wind.
static int altar_x(void){return 128+wind-season*3;}
static void sanctuary(int s){
    int x=altar_x();
    level=211;
    sky(11,130);
    ridge(137,77,75,129,61,86,2);
    ridge(148,96,42,122,207,76,2);
    ridge(168,56,30,102,33,114,2);
    for(int j=0;j<29;j++){
        int a=roll(240);
        pine(a,183+roll(21),16+roll(32),trem(9),24+roll(30));
    }
    for(int j=0;j<11;j++)veil(roll(240),151+trem(9),47+roll(72),9+roll(15),31);
    bank(0,152,239,72,12);bank(1,161,239,67,18);
    pine(13,201,133,30,6);pine(231,211,98,-17,8);
    veil(x,124,51,60,42);
    for(int j=0;j<4;j++){
        int y=171+j*13,r=34+14*j;
        for(int i=0;i<7;i++)span(x-r-i,x+r+i,y+i,89-6*i);
        for(int i=7;i<13;i++)span(x-r-6,x+r+6,y+i,i==7?6:30+trem(3));
        for(int i=-r+6;i<r;i+=24){
            int a=x+i+trem(5);
            line(a,y+6,a+1,y+12,10);line(a,y+6,a+3,y,39);
        }
    }
    for(int side=-1;side<=1;side+=2){
        stroke(x+side*8,154,x+side*11,173,2,1,7);
        ibox(x+side*11-3,172,7,2,6);
        line(x+side*14,149,x+side*19,141,9);
        line(x+side*19,141,x+side*12,144,12);
    }
    for(int i=0;i<12;i++)span(x-16+i*2/3,x+16-i*2/3,147+i,i==1||i==8?66:9);
    for(int j=-10;j<=10;j+=5)dot(x+j,152,1,232);
    for(int i=0;i<8;i++)stream_stone(roll(240),227+roll(19),11+roll(21),6+roll(8),10+roll(16));
    (void)s;
}
static void altar_fire(int t){
    int x=altar_x(),phase=t*9+air;
    for(int i=0;i<5;i++){
        int h=(i==2?31+season*3:16)+wave(phase+i*42)/9;
        for(int k=0;k<h;k++){
            int a=x+(i-2)*4+(wave(phase-k*6)+wind)*k/(h*7)+k/6;
            int r=(h-k)*5/h;
            span(a-r,a+r,146-k,bound(215-k*20/h+i%3,194,219));
        }
    }
    span(x-16,x+16,147,198);
    for(int j=0;j<16;j++){
        int k=(t*2+j*19+air)%68;
        int a=x+(j*13%21)-10+k/4+wave(j*53+k*4)/9;
        speck(a,133-k,210-k/4);
        if(k<34)speck(a,134-k,203);
    }
}
static void landscape(int id,int k,int s){
    int x=wind;
    switch(id){
    case 0:garden(k,s);break;
    case 1:
        sky(114+6*k,168);
        ridge(197,42,133,169,206,95,1);
        plum(1+s);break;
    case 2:
        sky(142-8*k,183);
        ridge(115,65,98,181,155,87,1);ridge(134,56,69,162,52,92,2);
        ridge(151,80,43,136,230,101,2);
        lake(168,98,diffuse_water,0);bank(0,62,160,22,44);
        hall(31,157,17,7,0);bank(1,85,194,31,30);pine(209,176,76,-19,19);
        skiff(52+20*k+x/2,167+s*2,16,0,0);
        flock(100+x,90,3+s,1,35);reeds(1,16);break;
    case 3:
        sky(88,166);sky_disc(73+x,80+7*k,19,0);
        ridge(141,35,111,170,203,124,1);
        lake(165,114,73+x,186);
        bank(1,88,161,11,64);bank(0,123,206,18,52);
        flock(30+x,57+k*7,7,2,41);
        reeds(0,22);reeds(1,13);break;
    case 4:{
        sky(37-8*k,147-13*k);sky_disc(crescent_x(),crescent_y(),16+k,216);
        ridge(130,60,59,120,42,73,2);
        ridge(157,72,28,85,202,98,2);
        wash(224,255,0x516d7d,0xc7dee1);
        lake(94-8*k,12,diffuse_water,0);
        landing(0,41+x/3,161,170,8);
        landing(1,58+x/2,160,166,12);
        bank(1,85,160,31,10);
        int tower_x=183+x/2;
        for(int i=0;i<16;i++)
            span(tower_x-16-i/2,tower_x+16+i/2,145+i,i%4==0?31:11);
        tower(tower_x,144,20,k>0);
        hall(116+x/2,161,53,22,k>0);
        pine(21,167,97,24,5);pine(228,169,68,-9,5);
        skiff(36+k*31,181,11,0,1);reeds(1,21);break;
    }
    case 5:
        sky(21,129);sky_disc(130-x,99-k*3,25+s*2,190);
        ridge(148,57,64,131,27,101,1);ridge(149,33,45,120,196,78,1);
        lake(120,24,130-x,175);bank(1,108,188,32,14);
        pine(225,172,135,-30,5);
        pine(199,177,58,-17,12);
        dot(163,166,2,5);stroke(163,167,168,174,1,3,8);line(162,169,157,166,7);
        bank(0,71,214,28,21);reeds(0,12);break;
    case 6:
        sky(89+4*k,177);sky_disc(169+x/2,80+4*k,24,0);
        ridge(142,49,92,150,29,123,2);
        ridge(148,30,80,154,207,92,1);
        camp();flock(37+x,67,7,2,27);break;
    case 7:waterfall(s);break;
    case 8:
        grove(s);break;
    case 9:
        sky(117-6*s,183);
        ridge(105,62+s*6,115,181,143+x,84,2);
        ridge(123,72,93,182,48+x,97,1);
        ridge(143,74,70,177,180+x,77,2);
        ridge(160,60,51,165,21,68,2);
        lake(162,108,0,0);
        skiff(50+29*k,171,12,1,0);
        bank(1,79,198,30,26);pine(219,179,55,-16,23);
        flock(34+x,99-s*6,5,1,35);break;
    case 11:temple(s);break;
    case 12:westward(s);break;
    case 13:spring(s);break;
    case 14:evening_lotus(k);break;
    case 15:sanctuary(s);break;
    default:cliffs(s);break;
    }
}
uint8_t *ink_motion(uint32_t tick){
    if(last_tick==tick)return paper;
    last_tick=tick;
    clear_motion();
    moving=1;
    int t=(int)(tick&0x00ffffffu);
    if(flight.n)distant_birds(t);
    switch(subject){
    case 1:petals(t);break;
    case 3:near_geese(t);break;
    case 4:river_lights(t);break;
    case 5:moonlight(t);break;
    case 6:
        banner(47+wind/3,89,28,t*10);
        banner(126,112,21,t*10+17);
        banner(194,131,14,t*10+41);break;
    case 7:running_water(t);break;
    case 8:breeze(t);break;
    case 10:storm(t);break;
    case 11:case 12:case 13:drifting(t);break;
    case 14:lotus_flight(t);break;
    case 15:altar_fire(t);break;
    }
    moving=0;
    return paper;
}
enum { INK_TITLES=sizeof pigments/sizeof *pigments };
uint8_t *ink_draw(int id,int stage,uint32_t seed){
    id=bound(id,0,INK_TITLES-1);season=bound(stage,0,4);
    clear_motion();subject=id;flight.n=0;
    flipped=(seed&1u)==0;
    uint32_t key=seed^(0x9e3779b9u*(unsigned)(id+1));
    stroke_seed=key?key:1;
    salt();air=roll(246);wind=trem(16);level=152+trem(5);
    palette(id);
    static const int rise[5]={0,1,2,4,1};
    landscape(id,season,rise[season]);
    for(int j=0;j<240;j++){
        int fibre=trem(2);
        for(int i=0;i<240;i++){
            uint8_t *at=paper+240*j+i;
            if(*at<192)*at=bound(*at+fibre+trem(4),0,191);
        }
    }
    // Fold the composition on the vertical axis for alternate landscape seeds.
    if(flipped)for(int y=0;y<240;y++)for(int x=0;x<120;x++){
        uint8_t *a=paper+240*y+x,*b=paper+240*y+239-x,t=*a;
        *a=*b;*b=t;
    }
    stamp();
    last_tick=~0u;
    return ink_motion(0);
}
uint16_t *ink_colors(void){return ink_table;}
