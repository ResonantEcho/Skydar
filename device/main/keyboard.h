#pragma once
#include <cstdio>
#include <cstring>
#include "canvas.h"

// Single-line editor for printable ASCII. Both hit-testing and drawing consume
// the same key geometry. No password copies are needed for masking or clipping.
class Keyboard {
    enum Action { Shift=128, Symbols, Delete, Left, Right, Reveal, Cancel, Submit, Reset };
    static constexpr unsigned bg=0x071325, dim=0xa8bed5, ink=0xf2f9ff, accent=0x46f4cf;
    int limit=0, caret=0;
    bool secret=false, shown=false, shifted=false, symbols=false;
    char title[64]{};

    template<class Key> void keys(Key key) const {
        key(574,10,96,48,Reset,"Clear");
        key(680,10,100,48,Cancel,"Cancel");
        if(secret) key(670,72,102,48,Reveal,shown?"Hide":"Show");
        auto row=[&](int x,int y,int pitch,const char* chars) {
            for(;*chars;++chars,x+=pitch) {
                char label[]={*chars,0};
                key(x,y,pitch-6,57,int(*chars),label);
            }
        };
        row(23,142,76,"1234567890");
        row(23,208,76,symbols?"!@#$%^&*()":shifted?"QWERTYUIOP":"qwertyuiop");
        row(23,274,76,symbols?"[]{}<>|`~\\":shifted?"ASDFGHJKL'":"asdfghjkl'");
        if(symbols) row(23,340,80,":;\"'?=+/");
        else {
            key(23,340,96,57,Shift,"Shift");
            row(127,340,76,shifted?"ZXCVBNM":"zxcvbnm");
        }
        key(663,340,114,57,Delete,"Delete");
        key(23,406,88,58,Symbols,symbols?"ABC":"#+=");
        row(118,406,58,"-_");
        key(234,406,162,58,' ',"Space");
        row(403,406,58,".,");
        key(519,406,54,58,Left,"<");
        key(580,406,54,58,Right,">");
        key(641,406,136,58,Submit,"Done");
    }
    void field(Canvas& c) const {
        const int n=std::strlen(value), room=secret?606:715;
        const bool mask=secret && !shown;
        auto width=[&](int i) {return mask?17:int(Canvas::glyph(value[i],24).advance);};
        int first=caret, used=0;
        while(first>0 && used+width(first-1)<=room-24) used+=width(--first);
        int x=40;
        if(first) c.text(25,85,"<",16,dim);
        for(int i=first;i<=n;i++) {
            if(i==caret) c.box(x-2,81,2,30,accent);
            if(i==n) break;
            if(x+width(i)>40+room) {c.text(42+room,85,">",16,dim);break;}
            if(mask) c.disk(x+8,96,4,ink);
            else {
                char glyph[]={value[i],0};
                c.text(x,83,glyph,24,ink);
            }
            x+=width(i);
        }
    }
public:
    char value[65]{};

    void clear() {
        volatile char* p=value;
        for(unsigned i=0;i<sizeof value;i++) p[i]=0;
        caret=limit=0;
        secret=shown=shifted=symbols=false;
        title[0]=0;
    }
    void begin(const char* heading,const char* initial,int maxLength,bool hide) {
        clear();
        limit=std::max(0,std::min(maxLength,64));
        secret=hide;
        std::snprintf(title,sizeof title,"%s",heading?heading:"");
        while(title[0] && Canvas::width(title,24)>425) title[std::strlen(title)-1]=0;
        if(initial) {
            while(caret<limit && initial[caret]>=32 && initial[caret]<=126) {
                value[caret]=initial[caret];
                ++caret;
            }
        }
    }
    void draw(Canvas& c) const {
        c.box(0,0,800,480,bg);
        c.text(23,20,title,24,ink);
        char counter[20];
        std::snprintf(counter,sizeof counter,"%d / %d",int(std::strlen(value)),limit);
        c.center(512,25,counter,16,int(std::strlen(value))==limit?0xffcd63:dim);
        c.round(20,65,760,63,15,0x32617a);
        c.round(22,67,756,59,13,0x0b1e36);
        field(c);
        keys([&](int x,int y,int w,int h,int code,const char* label) {
            const bool active=code==Submit || (code==Shift && shifted);
            const bool letter=code<128 && code!=' ';
            unsigned color=active?bg:code==Cancel?0xffa9ac:letter?ink:accent;
            unsigned tile=active?accent:letter?0x213c5c:0x132942;
            c.round(x,y,w,h,11,tile);
            if(code==Left || code==Right) {
                int u=x+w/2,v=y+h/2,s=code==Left?-1:1;
                c.line(u-10*s,v,u+10*s,v,color,3);
                c.line(u+2*s,v-8,u+10*s,v,color,3);
                c.line(u+2*s,v+8,u+10*s,v,color,3);
                return;
            }
            const int size=(letter || code==Submit)?24:16;
            c.center(x+w/2,y+h/2-size/2-1,label,size,color);
        });
    }
    // -1 cancels and clears, 1 submits. Caller must clear after consuming value.
    int tap(int x,int y) {
        int code=0;
        keys([&](int a,int b,int w,int h,int k,const char*) {
            if(x>=a && y>=b && x<a+w && y<b+h) code=k;
        });
        const int n=std::strlen(value);
        switch(code) {
        case Submit: shown=false; return 1;
        case Cancel: clear(); return -1;
        case Reset:
            for(char& ch:value) ch=0;
            caret=0; shifted=shown=false; break;
        case Shift: shifted=!shifted; break;
        case Symbols: symbols=!symbols; shifted=false; break;
        case Reveal: shown=!shown; break;
        case Left: if(caret>0) --caret; break;
        case Right: if(caret<n) ++caret; break;
        case Delete:
            if(caret>0) {
                std::memmove(value+caret-1,value+caret,n-caret+1);
                --caret;
            }
            break;
        default:
            if(code>=32 && code<=126 && n<limit) {
                std::memmove(value+caret+1,value+caret,n-caret+1);
                value[caret++]=char(code);
                if(code>='A' && code<='Z') shifted=false;
            }
        }
        return 0;
    }
};
