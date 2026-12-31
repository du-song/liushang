// SPDX-License-Identifier: AGPL-3.0-only
// A reading is reconstructed at a phrase boundary. No heap, recursive
// composition or consumption of the transport's REC / roam random state.
enum { LS_RISE, LS_TWO_WAVES, LS_EARLY, LS_SUSPENDED };
enum { LS_CLEAR, LS_FIRM, LS_OPEN, LS_STILL, LS_FIERY };
enum { LS_KEEP, LS_WEAVE, LS_EASE, LS_BARE, LS_BEAT };
typedef struct {
    LS_Note notes[18]; // upper bound checked when baking the score
    uint8_t arc,mood,group,span,role,linked,previous;
    int8_t shade,ornament,lift;
} LS_Reading;
static LS_Reading ls_reading;

static const LS_Note *ls_phrase_notes(void){
    return ls.v.now.original ? ls_head+ls.line.index : ls_reading.notes;
}
static int ls_subject(int id,int b){
    return b==3||b==24||((id==1||id==12)&&b==13);
}
static int ls_answer_line(int b){
    return b==6||b==12||b==16||b==19||b==21;
}
static int ls_wave_line(int b){
    // The wave figures in River.score, indexed from zero.
    return b==2||b==4||b==6||b==7||(b>=10&&b<=12)||
        (b>=14&&b<=16)||(b>=18&&b<=20)||b==22||b==25||b==27;
}
static int ls_double_strike(int b){
    return b==0||b==17||b==21||b==23;
}
// Return the score index rather than copying tables. R1 keeps the original
// independent draw. R2 pairs question and reply and anchors the recapitulation.
static int ls_source(int b){
    const LS_Take *c=&ls.v.now;
    int f=c->knob[0],id=c->id;
    int draw=ls_subject(id,b)?3:b;
    if(!c->original&&id==2&&f&&ls_answer_line(b))draw=b-1;
    int ticket=(int)(ls_hash(c->seed+draw)%100);
    int bank=f>=75?(ticket<(f-75)*4?0:1):(ticket<f*4-200?1:2);
    if(!id)bank=ticket<f?(int)(c->seed%3):ticket%3;
    else if(!f){id=0;bank=ticket%3;}
    else if(f<50&&ticket>2*f)id=0;
    return id*3+bank;
}

// The four contours move both weight and space. A suspended crest can
// rise in register without being the loudest point. No added controls.
static void ls_contour(void){
    static const int8_t contour[4][10]={
        {-14,-5,  2,-10,  1,  8, 17, 8,-10,-22},
        {-10,-2, 13,-23, -7, 15, 19, 5,-12,-20},
        { -5, 8, 19, 13, 21,-12,-16,-8, -7,-22},
        {-12, 1, -7,  5, 11, -5,-18,-9, -1,-18}
    };
    static const int8_t touch[5][3]={
        {0,-6,0},{6,-3,-1},{-2,4,1},{-6,-10,0},{7,9,1}
    };
    LS_Reading *d=&ls_reading;
    const LS_Take *c=&ls.v.now;
    int b=ls.v.bar,section=ls.v.chapter;
    uint32_t h=ls_hash(c->seed+3299u*c->id+0x623af91u);
    int mood=(int)(h%5u),draw=(int)((h>>9)%100u);
    int slow=c->bpm<70;
    int arc=draw<35?LS_RISE:draw<60?LS_TWO_WAVES:
        draw<(slow?75:90)?LS_EARLY:LS_SUSPENDED;
    int strength=ls_bound(c->knob[2]*3,0,100);
    int start=ls_cut[section],n=ls_cut[section+1]-start,at=b-start;
    // Each six-line passage has a 2+4 or 4+2 span. In the development
    // two four-line spans leave room for a single breath before the crest.
    int split=n==9?4:((h>>(14+section))&1)?2:4;
    d->group=start+(at<split?0:split);
    d->span=at<split?split:ls_bound(n-split,1,4);
    if(n==3||at==8){d->group=b;d->span=1;}
    unsigned band=ls_hash(h+d->group*157u);
    d->role=LS_KEEP;
    if(b>=3&&b<28&&at!=8&&strength){
        int toss=(int)(band%100u);
        d->role=toss<21?LS_WEAVE:toss<40?LS_EASE:toss<57?LS_BARE:toss<75?LS_BEAT:LS_KEEP;
        if(arc==LS_TWO_WAVES&&d->group==9)d->role=LS_EASE;
        if(arc==LS_EARLY&&d->group==18)d->role=LS_BARE;
        if(arc==LS_SUSPENDED&&d->group==18)d->role=LS_EASE;
        if(arc==LS_RISE&&d->group==18)d->role=LS_WEAVE;
    }
    d->arc=arc;d->mood=mood;
    int curve=contour[arc][b/3];
    int swell=d->span==1?0:(b-d->group)*12/(d->span-1)-6;
    if(b==17||b==23)swell-=10;
    if(b==29)swell-=5;
    d->shade=(curve+swell+touch[mood][0])*strength/100;
    d->ornament=touch[mood][1]*strength/100;
    d->lift=(arc==LS_SUSPENDED&&section==3?1:touch[mood][2])*strength/100;
}

// A pulse phrase borrows an eighth from its neighbour. Reconstruct the
// same pair from either side, without shifting the next cycle or downbeat.
static int ls_borrow(int b,int freedom){
    int left=b&1?b:b-1;
    if(left!=5&&left!=15&&left!=19&&left!=25)return 0;
    unsigned draw=ls_hash(ls.v.now.seed+left*701u+937u);
    if((int)(draw%100u)>=freedom)return 0;
    int sign=(draw>>9)&1?1:-1;
    int give=left+(sign>0),take=left+(sign<0);
    LS_Line from=ls_lines[ls_source(give)*30+give];
    LS_Line to=ls_lines[ls_source(take)*30+take];
    if(from.length<ls_head[from.index+from.count-1].a+3||to.length>36)return 0;
    return b==give?-2:2;
}

// A recurring agogic figure is stated over two or four phrases. Stretch
// the note before a delayed attack, and move its release with it. The
// original onset order, unbroken fast runs and metre-defining calls survive.
static void ls_phrase_rhythm(void){
    LS_Reading *d=&ls_reading;
    const LS_Take *c=&ls.v.now;
    int b=ls.v.bar,n=ls.line.count,len=ls.line.length;
    const LS_Note *src=ls_head+ls.line.index;
    for(int j=0;j<n;j++)d->notes[j]=src[j];
    int freedom=ls_bound(c->knob[2]*(150-c->knob[0])/100,0,95);
    if(!freedom||ls_subject(c->id,b)||b==29)return;
    unsigned word=ls_hash(c->seed+c->id*149u+d->group*181u+8123u);
    int pulse=c->palette==2,blade=c->knob[0]&&c->id==10&&ls_double_strike(b);
    int water=c->id==7&&c->knob[0]&&ls.v.chapter==3;
    int spacious=d->mood==LS_STILL||d->mood==LS_OPEN;
    int shift=spacious?1:-1;
    int original=len,extend=0;
    if(pulse)extend=ls_borrow(b,freedom);
    else if(ls_roll(0,90)<freedom){
        int kind=ls_roll(0,91);
        extend=kind<(spacious?66:38)?2:kind<87?-2:0;
        if(spacious&&kind<14)extend=3;
        if(water&&extend<0)extend=0;
    }
    // Never lose the final stroke. A shorter line consumes available
    // sustain first, a longer line is carried by the final note, not silence.
    extend=ls_bound(extend,src[n-1].a+1-len,38-len);
    len+=extend;
    ls.line.length=len;
    int stride=2+(int)(word%3);
    for(int j=1;j<n;j++){
        int a=src[j].a;
        if(blade&&j==1)continue;
        if(ls_roll(j,92)>=freedom)continue;
        int pos=(j+(int)(word>>8)%stride)%stride;
        int move=pos==0?shift:pos==1?-shift:0;
        if(pulse&&a%4==0&&j!=n-1)move=0;
        if(d->mood==LS_FIERY&&j==n-1)move=-1;
        if(src[j-1].a+1==a&&j+1<n&&a+1==src[j+1].a)move=0;
        int low=d->notes[j-1].a+1,high=j+1<n?src[j+1].a-1:len-1;
        d->notes[j].a=ls_bound(a+move,low,high);
    }
    for(int j=0;j<n;j++){
        int next=j+1<n?d->notes[j+1].a:len;
        int gap=(j+1<n?src[j+1].a:original)-src[j].b;
        if(j+1<n&&d->mood==LS_CLEAR&&next-d->notes[j].a>=4)gap++;
        d->notes[j].b=ls_bound(next-gap,d->notes[j].a+1,next);
    }
}
static int ls_line_transpose(int b){
    const LS_Take *c=&ls.v.now;
    if(b<=8||b>=23||ls_subject(c->id,b))return 0;
    return (int)(ls_hash(c->seed+b*307u+59u*829u)%100)<c->knob[2]/2?
        (int)(ls_hash(c->seed+b*307u+35u*829u)%100u)%3-1:0;
}
// Use the actual last attack during playback. After a direct seek the
// same pitch class can be derived from the preceding score in constant time.
static void ls_link(int id){
    LS_Reading *d=&ls_reading;
    int b=ls.v.bar;
    d->linked=(id==2&&ls_answer_line(b))||(id==7&&ls_wave_line(b));
    if(!d->linked)return;
    int prev=ls.last;
    if(!ls.grid){
        LS_Line before=ls_lines[ls_source(b-1)*30+b-1];
        prev=ls_head[before.index+before.count-1].key;
        int delta=ls_line_transpose(b-1);
        if(delta)prev=ls_move(prev,delta);
    }
    int k=ls_phrase_notes()[0].key;
    while(prev-k>6)prev-=12;
    while(k-prev>6)prev+=12;
    d->previous=prev;
}
