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
// light and a mineral accent. 0..191 watercolour, 192..223 warm, 224..255 mineral.
static const uint32_t pigments[11][8]={
 {0x092629,0x29544d,0x7a9b81,0xd5cf9f,0xfff5d7,0xb23620,0xffc56c,0x4d9982},
 {0x231e23,0x65534b,0xb69c80,0xe9d5b0,0xfff8e3,0x9b1b21,0xffb69a,0xfbebe0},
 {0x0e2425,0x2b5451,0x759888,0xd8ce9e,0xffedc7,0xaa321b,0xffba59,0x367e86},
 {0x191d26,0x565760,0x9c9490,0xe9c8a0,0xfff2da,0xb44524,0xffc67a,0xa47550},
 {0x060f1c,0x1f3546,0x4d6772,0xaeaaa0,0xffebbf,0xae321e,0xffdf86,0x345965},
 {0x0b1722,0x263e50,0x617776,0xbdbba1,0xfff3c7,0xae3823,0xffd583,0x376269},
 {0x2a191d,0x7b4532,0xba7949,0xe6b46b,0xffe6ad,0x86251a,0xffaf37,0x604042},
 {0x0c2c35,0x215665,0x69948d,0xd9c9a1,0xfff2d0,0xb03b23,0xffb846,0x3d8383},
 {0x190f1c,0x482031,0x8c4543,0xe28859,0xffdcc0,0xaa1815,0xffdc68,0xe5561a},
 {0x102634,0x32556a,0x7c999f,0xc5d0c6,0xf7f1dd,0x9f261e,0xf2a85b,0x438796},
 {0x12121c,0x3d3740,0x857873,0xc7b59a,0xf2deb3,0x91201a,0xff6623,0x4c4d56}
};
static void palette(int id){
    const uint32_t *p=pigments[id];
    for(int j=0;j<4;j++)wash(48*j,48*j+47,p[j],p[j+1]);
    wash(192,206,p[5],p[6]);wash(207,223,p[6],0xfff4ce);
    wash(224,240,p[1],p[7]);wash(241,255,p[7],p[4]);
}
static void speck(int x,int y,int c){
    if((unsigned)x<240&&(unsigned)y<240)paper[y*240+x]=(uint8_t)c;
}
static void span(int x,int b,int y,int c){
    if((unsigned)y>=240)return;
    if(x<0)x=0;
    if(b>239)b=239;
    while(x<=b)paper[y*240+x++]=(uint8_t)c;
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
static void sky(int top,int rim,int moonX,int moonY,int r,int sun){
    for(int y=0;y<240;y++){
        int c=mixi(top,rim,bound(y,0,level),level);
        int fog=wave(y*5+air)/12+wave(y*13+wind)/32;
        for(int x=0;x<240;x++){
            int col=c+fog+wave(2*y+x/4)/14+wave(y*9+x/9)/23;
            speck(x,y,bound(col,0,184));
        }
    }
    if(!r)return;
    veil(moonX,moonY,r*3,r*3,24);
    dot(moonX,moonY,r,sun);
    for(int i=0;i<4;i++){
        int y=moonY+trem(r),x=moonX-r-roll(16);
        if(i==1||i==3)span(x,x+r+roll(r+3),y,rim-12);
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
        if(glow&&roll(5)){
            int r=4+d/5,x=reflection+trem(r);
            int a=x-roll(r);
            span(a,x+roll(r),y,glow);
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
static void flock(int x,int y,int count,int wide,int c){
    for(int j=0;j<count;j++){
        int r=wide+roll(3),a=x+j*(wide*2+5),b=y+ia(j-count/3)*4+trem(3),dy=roll(3)?-r/2:2;
        line(a-r,b+dy,a,b,c);line(a,b,a+r,b+dy-1,c);
        if(r>=4)span(a-1,a+2,b,c);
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
// Tiles bow towards the eaves. Lanterns have a warm core and a broken reflection.
static void lantern(int x,int y,int r,int drop){
    line(x,y-drop,x,y,8);
    if(r>4)veil(x,y,2*r,2*r,28);
    for(int j=-r;j<=r;j++){
        int a=(r*4-j*j*2/r)/5;
        span(x-a,x+a,y+j,193+9-(j*j*8)/(r*r));
        if(r>=5){
            speck(x-a,y+j,192);speck(x+a,y+j,192);
            speck(x-a/2,y+j,195);speck(x+a/2,y+j,195);
            if(ia(j)<r-2)span(x-1,x,y+j,207);
        }
    }
    span(x-r/2,x+r/2,y-r,12);span(x-r/2,x+r/2,y+r,14);
    line(x,y+r+1,x,y+r+r/2+1,198);
    if(r>6)ibox(x-1,y+r+r/2,3,r/3,194);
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
    if(lights&&w>24){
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
static void bloom(int x,int y,int r,int c){
    static const int tx[5]={0,-3,-2,2,3},ty[5]={-3,-1,3,3,-1};
    if(r<2){dot(x,y,1,c);return;}
    for(int i=0;i<5;i++)dot(x+tx[i]*r/3,y+ty[i]*r/3,r-1,c+(i%3));
    dot(x,y,r-1,c<209?193:199);
    for(int i=0;i<5;i++)speck(x+tx[i]*r/4,y+ty[i]*r/4,216);
}
// Hold the silhouette steady while petals open and fall.
static void bark(int x,int y,int a,int b,int r){
    int n=ia(a-x)+ia(b-y)+1,bend=trem(10);
    int sx=x,sy=y;
    for(int j=0;j<=n;j++){
        int e=4*bend*j*(n-j)/(n*n),w=bound(r+2-3*j/n+trem(1),1,16);
        int u=mixi(x,a,j,n)+e,v=mixi(y,b,j,n)-e/2;
        stroke(sx,sy,u,v,w,w,8+roll(6));
        for(int t=0;t<w;t++){
            int m=u+trem(w),f=v+trem(w),z=roll(2);
            dot(m,f,z,10+roll(49));
        }
        sx=u;sy=v;
    }
    for(int t=0;t<r*3;t++){
        int j=roll(n),e=4*bend*j*(n-j)/(n*n);
        int u=mixi(x,a,j,n)+e+trem(r),v=mixi(y,b,j,n)-e/2+trem(r);
        line(u,v,u+(a-x)/7,v+(b-y)/7,22+roll(51));
    }
    dot(a-1,b,1+r,12);
    for(int j=0;j<r*3;j++){
        int u=a+trem(r),v=b+trem(r),z=roll(2);
        dot(u,v,z,roll(60));
    }
}
static void twig(int x,int y,int dx,int dy,int size,int depth,int flowers){
    int c=roll(18)+5;
    for(int j=0;j<3;j++){
        int nx=x+dx/3+trem(6),ny=y+dy/3+trem(5);
        int a=bound(size-j,0,size);
        stroke(x,y,nx,ny,a,bound(a-1,0,a),c);
        if(a>1)line(x-1,y,nx-1,ny,c+26);
        if(depth){
            int s=roll(2)?1:-1;
            twig(nx,ny,dx/3+dy*s/2,dy/3-dx*s/2,size/2,depth-1,flowers);
        }else{
            int early=roll(6),u=nx+trem(3),v=ny+trem(3),red=roll(5),a=roll(4);
            if(early<flowers)bloom(u,v,1+bound(a+flowers/3,0,3),red?192:218);
            else if(early==flowers)dot(u,v,1,192);
        }
        x=nx;y=ny;
    }
}
static void plum(int s){
    int x=226-wind/2,y=246;
    static const int points[7][2]={{194,195},{134,172},{102,131},{123,94},{110,73},{78,57},{67,30}};
    for(int j=0;j<7;j++){
        int nx=points[j][0]-wind/2+trem(7),ny=points[j][1]+trem(5);
        int r=12-j*2;
        bark(x,y,nx,ny,r);
        if(j==1)twig(nx,ny,55,-49,5,2,s);
        if(j==2)twig(nx,ny,-66,-9,3,2,s);
        if(j==4)twig(nx,ny,48,-40,3,2,s);
        if(j==5)twig(nx,ny,-49,-18,2,1,s);
        x=nx;y=ny;
    }
    twig(x,y,16,-43,1,1,s);
    for(int j=0;j<(season==4?24:s);j++){
        int a=roll(220),b=roll(205);
        dot(a,b,1,194);speck(a+2,b-1,198);
    }
}
static void goose(int x,int y,int w,int ang,int c){
    int v=ang*w/7;
    // Broad primaries and a fine reverse curve from breast to beak.
    for(int t=0;t<w;t++){
        int u=x+t/3,tall=y-t*6/5;
        int reach=1+(w-t)*3/5;
        span(u-3,u+reach+(t&1),tall,c+6+t/2);
        span(u-3,u+reach,tall+1,c+4+t/2);
        int b=y-w/3-t/3;
        line(x-t,b,x-t,b+(w-t)/2,c+10+t/3);
    }
    for(int i=0;i<5;i++){
        line(x+w/3-2,y-w+1,x+w/3+i-4,y-w*3/2+i*i/4,c+2);
        line(x-w/2,y-w/2+1,x-w-i,y-w/2+i-4,c+7);
    }
    stroke(x-w/2,y+1,x+w/2,y-v/2,1+w/10,1,c);
    line(x-w/2,y+1,x-w,y+v,c);
    line(x-w/2,y+2,x-w,y+v,c);
    dot(x-w,y+v,1+w/14,c);line(x-w-1,y+v,x-w-4,y+v+1,196);
    speck(x-w-1,y+v-1,163);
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
static void stamp(int x,int y){
    ibox(x,y,10,14,192);ibox(x+1,y+1,8,12,177);
    for(int i=0;i<2;i++){
        int k=y+i*6;
        ibox(x+2,k+2,5,1,192);ibox(x+3,k+3,1,3,192);
        ibox(x+5,k+4,2,1,192);ibox(x+7,k+2,1,4,192);
    }
}
static void caravan(int u,int y,int n){
    for(int j=0;j<n;j++){
        int x=u+13*j,v=y+wave(x*2)/7;
        dot(x,v,3,16);span(x-4,x+5,v,8);
        line(x+3,v,x+5,v-5,17);span(x+4,x+7,v-5,17);
        line(x+2,v,x+4,v+6,12);line(x-2,v,x-4,v+6,15);line(x-3,v-1,x-6,v+3,14);
        dot(x-1,v-7,1,7);ibox(x-2,v-5,3,4,j%3==0?192:40);
        if(j%4==2){
            line(x+2,v-2,x+2,v-27,15);
            for(int k=0;k<17;k++){
                int a=v-26+wave(11*k)/22;
                line(x+1-k,a,x+1-k,a+8-k/3,192+k/4);
            }
        }
    }
}
static void cliffs(int s){
    sky(44-s*6,164,97+wind-6*season,97-4*s,17+s*2,196);
    ridge(144,103,63,160,201,87,3);
    ridge(161,96,34,155,162,74,3);
    ridge(182,72,24,124,215,62,4);
    flock(22,72,5+s,2,8);
    lake(132,29,97+wind-6*season,194);
    bank(0,108,186,46,9);
    pine(34,157,61,20,8);
    stroke(-4,189,97,179,12,0,9);
    for(int k=0;k<10+s*7;k++){
        int u=roll(240),v=80+roll(154);
        line(u,v,u-6,v+15,roll(2)?140:50);
    }
}
static void landscape(int id,int k,int s){
    int x=wind,bright=s*3;
    switch(id){
    case 0:
        sky(105+7*k,177,67+x,82-5*k,12,185);
        ridge(123,79,100,171,161,90,2);ridge(146,68,63,153,33,88,2);
        lake(151,84,0,0);bank(1,83,169,24,31);
        pine(209,157,98,-12,26);pine(176,149,54,0,35);
        hall(174,163,33,14,0);bridge(83+x/2,175,59,18+s);
        if(k)skiff(28+32*k,185,11,0,0);
        bank(0,48,178,13,22);pine(19,172,62,11,22);
        bank(0,133,235,37,12);reeds(0,18);
        flock(65+x,85-s*4,4,1,38);break;
    case 1:
        sky(121+6*k,174,172+x/2-4*k,120-k*9,22+k*2,189);
        ridge(197,42,133,169,206,95,1);
        plum(1+s);break;
    case 2:
        sky(142-8*k,183,72+x,68+6*k,15,203);
        ridge(115,65,98,181,155,87,1);ridge(134,56,69,162,52,92,2);
        ridge(151,80,43,136,230,101,2);
        lake(168,98,72+x,178);bank(0,62,160,22,44);
        hall(31,157,17,7,0);bank(1,85,194,31,30);pine(209,176,76,-19,19);
        skiff(52+20*k+x/2,167+s*2,16,0,0);
        flock(100+x,90,3+s,1,35);reeds(1,16);break;
    case 3:
        sky(88,166,73+x,80+7*k,19,206);
        ridge(141,35,111,170,203,124,1);
        lake(165,114,73+x,186);
        bank(1,88,161,11,64);bank(0,123,206,18,52);
        flock(30+x,57+k*7,7,2,41);
        goose(160+x-11*k,88+k*15,17+s,3,18);
        goose(200+x/2-9*k,73+k*15,11,4,26);
        reeds(0,22);reeds(1,13);break;
    case 4:
        sky(37-8*k,147-13*k,146+x/2-8*k,103-7*k,16+k,212);
        ridge(130,60,59,120,42,73,2);
        ridge(157,72,28,85,202,98,2);
        lake(94-8*k,12,146+x/2-8*k,202);bank(1,178,166,21,12);
        tower(183+x/2,144,20,k>0);
        hall(116+x/2,161,53,22,k>0);
        if(!k)lantern(113+x/2,151,4,12);
        bridge(44,171,49,12);
        pine(21,167,97,24,5);pine(228,169,68,-9,5);
        for(int j=0;j<50;j++){
            int a=roll(160)+64,b=170+roll(48);
            if(roll(5)<s+1){int l=roll(7);span(a,a+l,b,193+roll(15));}
        }
        skiff(36+k*31,181,11,0,1);reeds(1,21);break;
    case 5:
        sky(21,129,130-x,99-k*3,25+s*2,190);
        ridge(148,57,64,131,27,101,1);ridge(149,33,45,120,196,78,1);
        lake(120,24,130-x,175);bank(1,108,188,32,14);
        pine(225,172,135,-30,5);
        pine(199,177,58,-17,12);
        dot(163,166,2,5);stroke(163,167,168,174,1,3,8);line(162,169,157,166,7);
        bank(0,71,214,28,21);reeds(0,12);break;
    case 6:
        sky(89+4*k,177,166+x,80+6*k,26,195);
        ridge(142,49,92,150,29,123,2);
        ridge(148,30,80,154,207,92,1);
        lake(139,79,0,0);
        bank(1,242,177,24,83);bank(0,155,206,37,66);
        caravan(9+12*k+x/2,158,11);flock(37+x,73,8,2,27);
        bank(1,124,238,50,35);break;
    case 7:
        sky(116+6*k,178,164+x,86-5*k,12,202);
        ridge(131,87,96,165,147,86,2);
        ridge(147,81+s*6,34,126,55,91,2);
        ridge(154,88,22,114,215,75,3);
        lake(114,55,0,0);
        falls(61+x/3,91-s*5,48+s*5,s);
        pine(214,149,58,-13,18);surge(s);
        flock(118+x/2,77,3,1,12);break;
    case 8:
        sky(42-6*k,142,94+x,98+5*k,19,202);
        ridge(143,66,52,105,215,132,1);
        lake(81,15,73,199);bank(1,171,168,18,20);
        tower(126,148,24,1);hall(175,158,39,16,1);
        for(int j=0;j<8;j++){
            int a=13+31*j,b=60+wave(19*j+k*7)/4;
            if(j)line(a-31,60+wave(19*(j-1)+k*7)/4,a,b,12);
            lantern(a,b+11,6,11);
        }
        lantern(37+x/2,101+k*4,19+bright,99);
        lantern(202,70+k*3,12+s,85);
        skiff(79+k*16,184,17,0,1);break;
    case 9:
        sky(117-6*s,183,0,0,0,0);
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
uint8_t *ink_draw(int id,int stage,uint32_t seed){
    id=bound(id,0,10);season=bound(stage,0,4);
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
    if((seed&1u)==0)for(int y=0;y<240;y++)for(int x=0;x<120;x++){
        uint8_t *a=paper+240*y+x,*b=paper+240*y+239-x,t=*a;
        *a=*b;*b=t;
    }
    int right=(id==1||id==3);
    stamp(right!=((seed&1u)==0)?217:13,id==8?161:54);
    return paper;
}
uint16_t *ink_colors(void){return ink_table;}
