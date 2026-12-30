// SPDX-License-Identifier: AGPL-3.0-only
// Liushang, 240 px. Standalone integer renderer shared by WebAssembly and FM-1.
// Coordinates are in the full painting. Its middle 144 rows form the panel inset.
// No image assets, heap, libc, floating point, or shared musical random state.
#include <stdint.h>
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
static const uint32_t pigments[11][8]={
 {0x092629,0x29544d,0x7a9b81,0xd5cf9f,0xfff5d7,0xb23620,0xffc56c,0x4d9982},
 {0x231e23,0x65534b,0xb69c80,0xe9d5b0,0xfff8e3,0x9b1b21,0xffb69a,0xfbebe0},
 {0x0e2425,0x2b5451,0x759888,0xd8ce9e,0xffedc7,0xaa321b,0xffba59,0x367e86},
 {0x191d26,0x565760,0x9c9490,0xe9c8a0,0xfff2da,0xb44524,0xffc67a,0xa47550},
 {0x060f1c,0x1f3546,0x4d6772,0xaeaaa0,0xffebbf,0xae321e,0xffdf86,0x345965},
 {0x0b1722,0x263e50,0x617776,0xbdbba1,0xfff3c7,0xae3823,0xffd583,0x376269},
 {0x2a191d,0x7b4532,0xba7949,0xe6b46b,0xffe6ad,0x86251a,0xffaf37,0x604042},
 {0x0c2c35,0x215665,0x69948d,0xd9c9a1,0xfff2d0,0xb03b23,0xffb846,0x3d8383},
 {0x190f1c,0x482031,0x8c4543,0xe28859,0xffdcc0,0xab1310,0xffb639,0xe5561a},
 {0x102634,0x32556a,0x7c999f,0xc5d0c6,0xf7f1dd,0x9f261e,0xf2a85b,0x438796},
 {0x12121c,0x3d3740,0x857873,0xc7b59a,0xf2deb3,0x91201a,0xff6623,0x4c4d56}
};
static void palette(int id){
    const uint32_t *p=pigments[id];
    for(int j=0;j<4;j++)wash(48*j,48*j+47,p[j],p[j+1]);
    wash(192,206,p[5],p[6]);wash(207,223,p[6],0xfff4ce);
    wash(224,240,p[1],p[7]);wash(241,255,p[7],p[4]);
    // Same cinnabar paste on every paper.
    ink_table[221]=pigment(174,36,25);
    ink_table[222]=pigment(246,132,78);
}
// Restore only tiles touched by the previous moving foreground. At most one
// copy per 8 x 8 tile, even when several feathers or ribs share the pixels.
enum { tile_limit=192 };
static struct {
    uint8_t pixels[tile_limit][64];
    uint16_t key[tile_limit];
} under
#ifdef INK_STORAGE
__attribute__((section(".pool")))
#endif
;
static uint8_t marked[30*30];
static int tiles,moving,flipped,subject;
static uint32_t last_tick;
static void copy_tile(uint8_t *to,int stride,const uint8_t *from,int step){
    for(int j=0;j<8;j++)
        for(int i=0;i<8;i++)to[j*stride+i]=from[j*step+i];
}
static uint8_t *tile_at(int key){
    return paper+(key/30)*8*240+(key%30)*8;
}
static void clear_motion(void){
    while(tiles){
        int k=under.key[--tiles];
        marked[k]=0;
        copy_tile(tile_at(k),240,under.pixels[tiles],8);
    }
}
static void speck(int x,int y,int c){
    if((unsigned)x>=240||(unsigned)y>=240)return;
    if(moving){
        if(flipped)x=239-x;
        if(x<31&&y>=192)return; // keep the seal clear
        int k=(y/8)*30+x/8;
        if(!marked[k]){
            if(tiles==tile_limit)return;
            marked[k]=1;
            under.key[tiles]=(uint16_t)k;
            copy_tile(under.pixels[tiles++],8,tile_at(k),240);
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
        int y0=bound(base-height*(b+shape)/256+roughness,-32,218);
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
// Two tapered fans meet at the wrist. The outer flight feathers trail the
// stroke so the wing folds on the upstroke and opens on the downstroke.
static void wing(int x,int y,int w,int phase,int side,int c){
    int shoulder=wave(phase),tip=wave(phase-25);
    int elbow=x+side*w/3,ey=y-w*(shoulder+21)/128;
    int end=elbow+(side>0?w*3/4:-w/5),ty=ey-w*tip/110;
    if(side<0)ty+=w/6;
    for(int j=0;j<=w;j++){
        int u=mixi(x,elbow,j,w),v=mixi(y,ey,j,w);
        span(u-w/5,u+w/4,v,c+8-j*5/w);
        int a=mixi(elbow,end,j,w),b=mixi(ey,ty,j,w);
        int feather=(w-j)*2/3;
        int gap=ia(tip)>34&&j>w*2/3&&j%3==0;
        line(a-(w-j)/7,b,a+feather-gap,b+1,c+3-j*3/w);
        if(j%3==0&&j>w/2)line(a,b,a+feather+2,b+(tip>0?-2:2),c-3);
    }
}
static void goose(int t,int x,int y,int w,int delay){
    int f=t+delay,run=f%66;
    // Three continuous beats, then extend both wings into a shallow glide.
    int phase=run<42?run*768/42+25:25+wave((run-42)*256/24)/10;
    y+=wave(f*4)/15-wave(phase)/40;
    int c=w<15?26:10;
    wing(x-1,y,w,phase,-1,c+21);
    line(x+2,y,x+w*2/3,y-2,c);
    line(x+w/3,y+1,x+w*2/3+2,y-1,c+8);
    for(int i=-w/2;i<=w/2;i++){
        int r=w/5-i*i*4/(w+1);
        if(r<0)r=0;
        line(x+i,y-r,x+i,y+r,c+14);
        if(r>0)speck(x+i,y+r,128);
    }
    // Breast, outstretched neck, cheek and bill.
    int a=x-w+1,b=y+wave(f*3)/38;
    for(int i=0;i<2+(w>=15);i++)line(x-w/4,y+i-1,a,b+i-1,c);
    dot(a,b,w>=15?2:1,c);span(a-4,a-2,b+1,193);
    speck(a+1,b+1,184);speck(a-1,b-1,165);
    wing(x+1,y-1,w,phase,1,c);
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
        int a=x-roll(w),b=x+roll(w);
        span(a,b,y+4+roll(6),warm?196:92);
    }
}
// A fitted silk shade: convex bamboo ribs, two lacquer collars, a gilt
// thread, a suspended knot and a tassel which follows the shade with a lag.
static void silk(int x,int y,int r,int phase){
    int h=r*10/11,core=wave(phase*2)/37,edge=r;
    for(int j=0;j<=h;j++){
        while(edge*edge*100+j*j*98>r*r*100)edge--;
        for(int s=-1;s<=1;s+=2){
            if(!j&&s==1)continue;
            for(int i=-edge;i<=edge;i++){
                int u=ia(i)*32/(edge+1),v=j*32/h;
                int c=200-(u*u*8+v*v*6)/1024+core;
                if(u>28||i==edge||i==-edge)c=192;
                else if(r>7&&(ia(i)==edge/2||ia(i)==edge*5/6||i==0))c-=3;
                else if(u<13&&v<20)c+=2;
                if(r>8&&(j==h-2||j==h*2/3))c-=1;
                if(r<=7&&u<21)c+=3;
                speck(x+i,y+s*j,bound(c,192,210));
            }
        }
    }
    int a=r/2;
    for(int s=-1;s<=1;s+=2){
        int v=y+s*h;
        span(x-a,x+a,v,13);
        span(x-a,x+a,v+s,8);
        if(r>7){span(x-a-1,x+a+1,v-s,201);span(x-a+1,x+a-1,v+s*2,194);}
    }
    int dx=wave(phase-33)*r/220,top=y+h+2;
    line(x,top,x+dx/2,top+r/4,196);
    if(r>7){
        dot(x+dx/2,top+r/4,2,192);speck(x+dx/2,top+r/4,205);
        for(int i=-1;i<=1;i++)
            line(x+dx/2,top+r/4+2,x+dx+2*i,top+r*3/4-ia(i),i?192:196);
    }
}
static void lantern(int x,int y,int r,int drop){
    line(x,y-drop,x,y,8);
    silk(x,y,r,0);
}
static int wire(int x){return 52-(x-112)*(x-112)/430;}
static void cords(void){
    for(int i=0;i<240;i++)speck(i,wire(i),8);
    veil(39+wind/2,106,53,54,29);
    veil(206,84,31,35,24);
}
static void hanging(int x,int hook,int y,int r,int phase,int swing){
    int a=x+wave(phase)*swing/64,b=y-ia(a-x)/5,cap=b-r*10/11;
    line(x,hook,a,cap-2,7);
    if(r>8){
        line(a,cap-7,a-r/3,cap,15);line(a,cap-7,a+r/3,cap,15);
        dot(a,cap-6,1,205);
    }
    silk(a,b,r,phase);
}
static void lights(int t){
    for(int j=0;j<7;j++){
        int a=12+36*j+(j==1?10:j==5?-5:0),b=wire(a);
        hanging(a,b,b+10+j%3*2,4+j%2,t*7+j*33,2);
    }
    hanging(206,0,84+season,13,t*6+116,6);
    hanging(39+wind/2,0,106+season,20,t*5+5,9);
    for(int j=0;j<14;j++){
        int x=34+wind/2+(j*31%25)+wave(t*3+j*41)/10;
        int y=167+j*5+wave(t*4+j*29)/33;
        span(x,x+3+ia(wave(7*t+j*38))/9,y,193+ia(wave(t*6+j*63))/8);
    }
}
static void moonlight(int t){
    // The small shades on the hall move only a pixel or two at this scale.
    if(subject==4){
        int x=116+wind/2;
        if(season){
            hanging(x-37,139,149,4,t*6,2);
            hanging(x+37,139,149,4,t*6+52,2);
        }else hanging(x-3,139,150,4,t*5+68,2);
    }
    int centre=subject==4?139+wind/2:130-wind;
    for(int j=0;j<12;j++){
        int x=centre+(j*29+air)%21-10+wave(t*3+j*22)/9;
        int y=174+j*5+wave(t*4+j*13)/38;
        int b=wave(t*6+46*j);
        if(b>0)span(x,x+1+b/8,y,subject==4?197+b/6:169+b/3);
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
    if(lights&&w>24&&subject!=4){
        lantern(x-r+1,y-h/2,3,h/2);lantern(x+r-1,y-h/2,3,h/2);
    }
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
        if(roll(2))span(x+i-1,x+i+1,y+a+1+trem(2),59);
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
    spray(213,90,179,13,5,open);spray(197,52,119,19,5,open);
    spray(206,121,229,36,4,open);spray(177,126,138,132,3,open);
    spray(135,96,69,33,5,open);spray(86,91,106,42,3,open);
    spray(68,106,26,73,3,open);spray(57,118,4,160,5,open);
    spray(44,131,8,187,5,open);spray(65,109,55,171,4,open);
    spray(114,155,84,112,4,open);spray(146,173,120,124,3,open);
    spray(161,176,188,141,3,open);spray(168,176,115,210,4,open);
}
static void petals(int t){
    int n=season==4?10:season+2;
    for(int i=0;i<n;i++){
        int f=(t+air+47*i)%152;
        int x=20+((i*67+air)%202)-f/4+wave(f*3+i*29)/7;
        int y=60+f+i*23%64;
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
static void surge(int s){
    // Continuous contour lines follow the currents. A breaking crest alternates banks.
    int phase=air+season*29;
    for(int y=133;y<267;y+=3){
        int x0=0,v0=y;
        for(int x=0;x<240;x++){
            int a=wave(x*2+wave(y*2+wind)+phase)/2+wave(3*x+y*2+phase)/6;
            int v=y+(a*(s+2))/11+wave(x*5-y+air)/21;
            int col=bound(132-(y-133)/2+wave(y*19)/4,10,180);
            if(x)line(x0,v0,x,v,col);
            if(roll(6)&&ia(a)>26)speck(x,v-1,164+roll(24));
            x0=x;v0=v;
        }
    }
    for(int k=0;k<1+s;k++){
        int cx=roll(223),cy=151+roll(64);
        for(int j=0;j<7;j++){
            int a=16+j*2,x0=cx-a,y0=cy;
            for(int u=0;u<215;u+=6){
                int r=a*(230-u)/230;
                int x=cx+wave(u-64)*r/64,y=cy-wave(u)*r/85;
                line(x0,y0,x,y,j%3?150+j*4:44);
                x0=x;y0=y;
            }
        }
    }
}
static void falls(int x,int y,int h,int s){
    for(int i=-8-s*2;i<=8+s*2;i++){
        int a=x+i,b=y+roll(15),v=bound(187-ia(i)*3+trem(13),112,191);
        for(int j=0;j<6;j++){
            int u=a+wave(j*48+air)/17+trem(1),n=b+h/6;
            line(a,b,u,n,v);a=u;b=n;
        }
        for(int j=0;j<12;j++){
            int u=a+trem(17),b=y+h+6+trem(9),z=roll(3);
            dot(u,b,z,154+roll(37));
        }
    }
}
// White carving on cinnabar. The two 16 x 16 matrices read 流觞, top down.
// y=193..231 is wholly outside the panel crop [48,192), even when mirrored.
static void stamp(void){
    static const uint16_t text[32]={
        0x0060,0x6020,0x37ff,0x10c0,0x0188,0xc304,0x67fe,0x2003,
        0x0248,0x1248,0x1248,0x2248,0x2248,0x6649,0x6449,0x484f,
        0x1040,0x3e7f,0x24c0,0x4880,0xff7e,0x490c,0x4918,0x7f7f,
        0x4925,0x4925,0x7f49,0x4949,0x4991,0x4911,0x8921,0x8746
    };
    int x=8,y=193;
    ibox(x+1,y,20,39,221);ibox(x,y+1,22,37,221);
    for(int j=1;j<38;j++){
        if(j!=13&&j!=32)speck(x+1,y+j,222);
        if(j!=20)speck(x+20,y+j,222);
    }
    span(x+1,x+20,y+1,222);span(x+1,x+20,y+37,222);
    for(int j=0;j<32;j++)for(int i=0;i<16;i++)
        if(text[j]&(0x8000>>i))speck(x+3+i,y+3+j+(j>=16),223);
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
static void cliffs(int s){
    // The return shares the exposition's storm intensity. Let the rain
    // thin out and the overcast lift as the final phrase settles.
    int clearing=season==4;
    sky(44-s*6+(clearing?16:0),164);
    ridge(144,103,63,160,201,87,3);
    ridge(161,96,34,155,162,74,3);
    ridge(182,72,24,124,215,62,4);
    flock(22,72,5+s,2,8);
    lake(132,29,diffuse_water,0);
    bank(0,108,186,46,9);
    pine(34,157,61,20,8);
    stroke(-4,189,97,179,12,0,9);
    for(int k=0;k<(clearing?6:10+s*7);k++){
        int u=roll(240),v=80+roll(154);
        line(u,v,u-6,v+15,roll(2)?140:50);
    }
}
static void landscape(int id,int k,int s){
    int x=wind;
    switch(id){
    case 0:
        sky(105+7*k,177);
        ridge(123,79,100,171,161,90,2);ridge(146,68,63,153,33,88,2);
        lake(151,84,0,0);bank(1,83,169,24,31);
        pine(209,157,98,-12,26);pine(176,149,54,0,35);
        hall(174,163,33,14,0);bridge(83+x/2,175,59,18+s);
        if(k)skiff(28+32*k,185,11,0,0);
        bank(0,48,178,13,22);pine(19,172,62,11,22);
        bank(0,133,235,37,12);reeds(0,18);
        flock(65+x,85-s*4,4,1,38);break;
    case 1:
        sky(121+6*k,174);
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
    case 4:
        sky(37-8*k,147-13*k);sky_disc(135+x/3-6*k,92-5*k,16+k,216);
        ridge(130,60,59,120,42,73,2);
        ridge(157,72,28,85,202,98,2);
        lake(94-8*k,12,146+x/2-8*k,202);bank(1,178,166,21,12);
        tower(183+x/2,144,20,k>0);
        hall(116+x/2,161,53,22,k>0);
        bridge(44,171,49,12);
        pine(21,167,97,24,5);pine(228,169,68,-9,5);
        for(int j=0;j<50;j++){
            int a=roll(160)+64,b=170+roll(48);
            if(roll(5)<s+1){int l=roll(7);span(a,a+l,b,193+roll(15));}
        }
        skiff(36+k*31,181,11,0,1);reeds(1,21);break;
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
    case 7:
        sky(116+6*k,178);
        ridge(131,87,96,165,147,86,2);
        ridge(147,81+s*6,34,126,55,91,2);
        ridge(154,88,22,114,215,75,3);
        lake(114,55,0,0);
        falls(61+x/3,91-s*5,48+s*5,s);
        pine(214,149,58,-13,18);surge(s);
        flock(118+x/2,77,3,1,12);break;
    case 8:
        sky(42-6*k,142);
        ridge(143,66,52,105,215,132,1);
        lake(81,15,diffuse_water,0);bank(1,171,168,18,20);
        tower(126,148,24,1);hall(175,158,39,16,1);
        cords();
        skiff(79+k*16,184,17,0,1);break;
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
    case 4:case 5:moonlight(t);break;
    case 6:
        banner(47+wind/3,89,28,t*10);
        banner(126,112,21,t*10+17);
        banner(194,131,14,t*10+41);break;
    case 8:lights(t);break;
    }
    moving=0;
    return paper;
}
uint8_t *ink_draw(int id,int stage,uint32_t seed){
    id=bound(id,0,10);season=bound(stage,0,4);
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
