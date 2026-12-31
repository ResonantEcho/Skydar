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
                std::memcpy(saved.get()+used,dst,n*2);
                used+=n;
            }
            float d=lo*dy-y*dx;
            for(int x=lo;x<=hi;x++,dst++,d+=dy) {
                // Leave bright symbols, labels and the home marker intact.
                uint16_t pixel=*dst;
                if((pixel>>11)>=(c.night?13:10) || (pixel&2016)>=(c.night?960:1216) ||
                   (pixel&31)>(c.night?7:24) || x*x+y*y<=81) continue;
                float along=x*dx+y*dy;
                if(along<=0) continue;
                float distance=std::abs(d);
                if(distance<1.3f) {
                    unsigned opacity=unsigned(std::min(32.f,(1.3f-distance)*32.f));
                    *dst=blend(pixel,edge,opacity);
                } else {
                    float fade=std::max(0.f,1.f-1.88073f*d/along);
                    *dst=blend(pixel,glow,unsigned(19.f*fade*fade));
                }
            }
        }
    }
};
struct Frame {
    uint16_t* buffer=nullptr;
    Sweep sweep;
    skydar::Frame traffic{};
    int selected=-1,temp=0;
    double lat=0,lon=0;
    bool night=false,online=false,personal=false,mapped=false,metric=false;
    char status[80]{};
    bool reuse(Canvas& c,const skydar::Frame& f,int index,int temperature,double a,double b,
               bool connected,bool source,bool map,bool celsius,const char* message) {
        if(!message) message="";
        bool same=sweep.ready && buffer==c.pixels && night==c.night && selected==index &&
            temp==temperature && lat==a && lon==b && online==connected && personal==source &&
            mapped==map && metric==celsius && !std::strcmp(status,message) &&
            !std::memcmp(&traffic,&f,sizeof f);
        buffer=c.pixels;
        if(same) {sweep.restore(c);return true;}
        std::memcpy(&traffic,&f,sizeof f);
        selected=index;temp=temperature;lat=a;lon=b;night=c.night;
        online=connected;personal=source;mapped=map;metric=celsius;
        std::snprintf(status,sizeof status,"%s",message);
        return false;
    }
};
inline Frame& frame(uint16_t* pixels) {
    static Frame frames[2];
    return frames[frames[0].buffer && frames[0].buffer!=pixels?1:0];
}
}
