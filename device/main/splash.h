#pragma once
#include "canvas.h"
#include "updates.h"
#include <cstdio>
#include <cmath>
#ifdef ESP_PLATFORM
#include "esp_app_desc.h"
#endif

namespace intro {
constexpr unsigned duration=5200;
inline const char* version() {
#ifdef ESP_PLATFORM
    return esp_app_get_description()->version;
#else
    return "1.0.0-rc.22";
#endif
}
// Local emblem coordinates. Mirror about the aircraft's northeast heading.
inline void wing(Canvas& c,int x,int y,int root,int length,int depth,bool right) {
    for(int i=0;i<length;i++) {
        const int taper=depth-(depth-5)*i/length;
        const int a=root-i,b=-root-i/5;
        const unsigned paint=Canvas::mix(right?0x5489ee:0x79f7ec,
                                         right?0xcd98fd:0xc3feff,i,length);
        auto stroke=[&](int start,int end,unsigned color){
            if(right) c.line(x-b-start,y-a,x-b-end,y-a,color,1);
            else c.line(x+a,y+b+start,x+a,y+b+end,color,1);
        };
        stroke(-2,taper+2,0x0b1a30);
        stroke(0,taper,paint);
        stroke(0,1,0xe4ffff);
        stroke(taper*2/3,taper,right?0x6055bc:0x2686be);
    }
}
inline void emblem(Canvas& c,unsigned ms) {
    constexpr int x=400,y=136;
    constexpr float rad=0.01745329252f;
    // The glow is drawn in concentric steps to avoid full-frame blending.
    for(int r=129;r>=98;r-=2)
        c.circle(x,y,r,Canvas::mix(0x0e1b29,0x16505d,(129-r)*(129-r),1024),3);
    c.disk(x,y,97,0x0c1c30);
    c.disk(x,y,87,0x10334a);
    const float angle=(360.0f*ms/duration-48)*rad;
    for(int i=0;i<169;i++){
        float a=angle-(168-i)*0.008f;
        c.line(x,y,x+int(85*std::sin(a)),y-int(85*std::cos(a)),
               Canvas::mix(0x10334a,0x1e7c79,i,168),2);
    }
    for(int r:{29,58,86}) c.circle(x,y,r,0x357284,2);
    c.line(x-86,y,x+86,y,0x357284,1);
    c.line(x,y-86,x,y+86,0x357284,1);
    c.line(x,y,x+int(85*std::sin(angle)),y-int(85*std::cos(angle)),0x5ae6d5,2);
    constexpr unsigned spectrum[]={0x71f3c5,0xffd483,0xf5a623,0xd69adc,0x8c90ff,
                                   0x3b82f6,0x41b8ed,0x29d3b8,0x71f3c5};
    for(int i=0;i<720;i++) {
        const float a=i*0.5f*rad;
        const auto tint=Canvas::mix(spectrum[i/90],spectrum[i/90+1],i%90,90);
        c.disk(x+std::lround(98*std::sin(a)),y-std::lround(98*std::cos(a)),3,tint);
        if(i%15==0) {
            const int inner=i%90?81:76;
            c.line(x+int(inner*std::sin(a)),y-int(inner*std::cos(a)),
                   x+int(85*std::sin(a)),y-int(85*std::cos(a)),tint,2);
        }
    }
    for(bool right:{false,true}) {
        wing(c,x,y,12,66,23,right);
        wing(c,x,y,-30,24,12,right);
    }
    // Layer the fuselage outline, underside and highlight in separate passes.
    for(int layer=0;layer<3;layer++) for(int i=-46;i<=42;i++) {
        int r=std::min(10,4+(i+46)/6);
        if(i>35) r-=(i-35)/2;
        if(layer==0) c.disk(x+i,y-i,r+2,0x091a32);
        else if(layer==1) c.disk(x+i,y-i,r,Canvas::mix(0x5282eb,0xffcd79,i+46,88));
        else c.disk(x+i-2,y-i-2,r-3,Canvas::mix(0x9be6ff,0xfffcee,i+46,88));
    }
    c.line(x+29,y-36,x+35,y-36,0x185579,3);
    c.line(x+35,y-36,x+36,y-29,0x185579,3);
}
inline void draw(Canvas& c,unsigned ms,bool about=false) {
    constexpr unsigned mint=0x29d3b8;
    c.box(0,0,800,480,0x0d1520);
    emblem(c,ms);
    int pen=400-(Canvas::width("SKYDAR",40)+5*6)/2;
    int i=0;
    for(char ch:"SKYDAR"){
        if(!ch) break;
        char glyph[]={ch,0};
        c.text(pen,260,glyph,40,Canvas::mix(0x53aeff,0x57f0c7,i++,5));
        pen+=Canvas::width(glyph,40)+6;
    }
    char label[48];
    std::snprintf(label,sizeof label,"Version %s",version());
    c.center(400,316,label,24,0xa8bfd4);
    c.center(400,365,"Developed by Joshua Franklin",24,0xe9f2fa);
    if(about) {
        c.center(400,407,"Map data: GeoNames (CC BY 4.0) / US Census TIGER/Line",16,0xa8bfd4);
        auto result=updates::state.load();
        c.round(14,431,110,44,10,0x203754);
        c.center(69,443,"Back",18,0xe9f2fa);
        c.center(355,444,updates::message(result),16,mint);
        c.round(582,431,204,44,10,0x204778);
        c.center(684,443,result==updates::Pending?"Checking...":"Check updates",18,0xe9f2fa);
    }
    else {
        c.round(304,433,192,4,2,0x213a4f);
        c.round(304,433,4+188*std::min(ms,duration)/duration,4,2,mint);
    }
}
}
