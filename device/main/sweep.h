#pragma once
#include "canvas.h"
#include "traffic.h"
#include <memory>
#include <cstdio>

// A frame belongs to its LCD back buffer. Restore only the previous sweep's
// scanlines. Never copy from, or modify, the buffer currently being scanned.
namespace motion {
struct Sweep {
    static constexpr int radius=208, capacity=14000;
    struct Span { short x,n; };
    Span rows[2*radius+1]{};
    int used=0;
    std::unique_ptr<uint16_t[]> saved;
    bool ready=false;
    void restore(Canvas& c) {
        int pos=0;
        for(int row=0;row<=2*radius;row++) {
            auto s=rows[row];
            if(!s.n) continue;
            std::memcpy(c.pixels+(row+240-radius)*800+s.x,saved.get()+pos,2*s.n);
            pos+=s.n;
        }
    }
    static uint16_t blend(uint16_t a,uint16_t b,unsigned level) {
        constexpr uint32_t mask=0x07e0f81fu;
        uint32_t p=(a|(uint32_t(a)<<16))&mask, q=(b|(uint32_t(b)<<16))&mask;
        uint32_t out=(p+(((q-p)*level)>>5))&mask;
        return uint16_t(out|(out>>16));
    }
    void paint(Canvas& c,float angle) {
        if(!saved) saved.reset(new(std::nothrow) uint16_t[capacity]);
        used=0;
        ready=bool(saved);
        const float a=angle*0.01745329252f;
        const float dx=std::sin(a),dy=-std::cos(a);
        const float tx=std::sin(a-0.48869219f),ty=-std::cos(a-0.48869219f);
        const auto glow=c.ink(0x16d7b4), edge=c.ink(0x8dffef);
        // Q12 projection keeps the inner loop integer-only. At radius 208
        // the scaled fade numerator remains below INT32_MAX.
        const int qx=std::lround(dx*4096),qy=std::lround(dy*4096);
        const int red=c.night?13:10,green=c.night?960:1216,blue=c.night?7:24;
        for(int y=-radius;y<=radius;y++) {
            auto& row=rows[y+radius];
            row.n=0;
            int reach=int(std::sqrt(float(radius*radius-y*y)));
            int lo=-reach,hi=reach;
            // Intersect this scanline with the two radial half planes.
            auto clip=[&](float m,float b) {
                if(std::abs(m)<0.00001f) { if(b<0) hi=lo-1;return; }
                float at=-b/m;
                if(m>0) lo=std::max(lo,int(std::ceil(at)));
                else hi=std::min(hi,int(std::floor(at)));
            };
            clip(dy,1.3f-y*dx);
            clip(-ty,y*tx);
            if(lo>hi) continue;
            int n=hi-lo+1;
            auto dst=c.pixels+(240+y)*800+240+lo;
            if(used+n>capacity) ready=false;
            if(ready) {
                row={short(240+lo),short(n)};
            }
            auto original=ready?saved.get()+used:nullptr;
            if(ready) used+=n;
            int d=lo*qy-y*qx,along=lo*qx+y*qy;
            for(int x=lo;x<=hi;x++,dst++,d+=qy,along+=qx) {
                uint16_t pixel=*dst;
                if(original) *original++=pixel;
                if((pixel>>11)>=red || (pixel&2016)>=green || (pixel&31)>blue ||
                   along<=0 || x*x+y*y<=81) continue;
                int distance=std::abs(d);
                if(distance<5325) {
                    *dst=blend(pixel,edge,std::min(32,(5325-distance)>>7));
                } else if(d>0) {
                    int fade=256-(481*d)/along;
                    if(fade>0) *dst=blend(pixel,glow,(19*fade*fade)>>16);
                }
            }
        }
    }
};
struct Frame {
    uint16_t* buffer=nullptr;
    Sweep sweep;
    Overlay overlay;
    std::unique_ptr<uint16_t[]> storage;
    bool partial=false, cards=false;
    void prepareOverlay() {
        if(!storage) storage.reset(new(std::nothrow) uint16_t[Overlay::capacity*128]);
        overlay.saved=storage.get();
        overlay.reset();
    }
    skydar::Frame traffic{};
    int selected=-1,temp=0;
    double lat=0,lon=0;
    bool night=false,online=false,personal=false,mapped=false,metric=false;
    char status[80]{};
    bool agesChanged=false;
    bool reuse(Canvas& c,const skydar::Frame& f,int index,int temperature,double a,double b,
               bool connected,bool source,bool map,bool celsius,const char* message) {
        if(!message) message="";
        // An age tick affects only the two badges unless a symbol goes stale.
        agesChanged=false;
        bool crossed=false;
        if(sweep.ready && f.snapshot && traffic.snapshot && traffic.count==f.count) {
            agesChanged=traffic.snapshotAge!=f.snapshotAge;
            traffic.snapshotAge=f.snapshotAge;
            for(int i=0;i<f.count;i++) {
                auto& old=traffic.targets[i].ageSec;
                auto age=f.targets[i].ageSec;
                if((old>180)!=(age>180)) crossed=true;
                if(i==index && old!=age) agesChanged=true;
                old=age;
            }
        }
        bool same=!crossed && sweep.ready && buffer==c.pixels && night==c.night && selected==index &&
            temp==temperature && lat==a && lon==b && online==connected && personal==source &&
            mapped==map && metric==celsius && !std::strcmp(status,message) &&
            !std::memcmp(&traffic,&f,offsetof(skydar::Frame,targets)+f.count*sizeof f.targets[0]);
        buffer=c.pixels;
        if(same) {sweep.restore(c);return true;}
        // Restore the sweep first, then undo aircraft, labels and telemetry.
        partial=sweep.ready && overlay.valid && night==c.night && lat==a && lon==b &&
            mapped==map && metric==celsius && temp==temperature && personal==source &&
            traffic.rangeNm==f.rangeNm && traffic.snapshot && f.snapshot &&
            !(selected>=0 && index<0);
        cards=partial && selected>=0;
        if(partial) {
            sweep.restore(c);
            overlay.restore(c.pixels);
        } else prepareOverlay();
        std::memcpy(&traffic,&f,sizeof f);
        selected=index;temp=temperature;lat=a;lon=b;night=c.night;
        online=connected;personal=source;mapped=map;metric=celsius;
        std::snprintf(status,sizeof status,"%s",message);
        return false;
    }
};
inline Frame frames[2];
inline unsigned slot(uint16_t* pixels) {
    return frames[0].buffer && frames[0].buffer!=pixels?1:0;
}
inline Frame& frame(uint16_t* pixels) {
    return frames[slot(pixels)];
}
}
