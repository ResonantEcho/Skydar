#pragma once
#include "canvas.h"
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
    return "1.0.0-rc.8";
#endif
}
inline void draw(Canvas& c,unsigned ms,bool about=false) {
    constexpr unsigned mint=0x46f4cf, white=0xf2f9ff;
    constexpr float rad=0.01745329252f;
    c.gradient(0,0,800,480,0,0x0b2039,0x040c1c);
    constexpr int x=400,y=150;
    for(int r:{316,266,221,177,137,111})
        c.circle(x,y,r,0x102942,1);
    for(int i=0;i<75;i++) {
        int u=(i*313+23)%800,v=(i*i*17+33)%480;
        if(std::abs(u-x)>197) c.disk(u,v,i%7==0?1:0,0x37627b);
    }
    c.disk(x,y,94,0x0e354d);
    c.disk(x,y,87,0x092239);
    float angle=(-290+360.0f*ms/duration)*rad;
    for(int i=0;i<175;i++){
        float a=angle-(174-i)*0.008f;
        c.line(x,y,x+int(84*std::sin(a)),y-int(84*std::cos(a)),
               Canvas::mix(0x092239,0x178781,i,175),2);
    }
    for(int r:{28,56,85}) c.circle(x,y,r,r==85?mint:0x22617a,r==85?2:1);
    for(int i=0;i<60;i++){
        float a=i*6*rad;
        int n=i%5?90:96;
        c.line(x+int(88*std::sin(a)),y-int(88*std::cos(a)),
               x+int(n*std::sin(a)),y-int(n*std::cos(a)),i%5?0x48718d:0x84b6d0,2);
    }
    c.line(x,y,x+int(84*std::sin(angle)),y-int(84*std::cos(angle)),mint,2);
    for(int i=0;i<3;i++) {
        int u=x+(i==0?-48:i==1?54:-33),v=y+(i==0?-31:i==1?20:54);
        c.disk(u,v,7,0x164e60);c.disk(u,v,3,i==1?0xffcb64:mint);
    }
    // Swept wings and tail, northeast heading.
    c.line(379,171,425,125,white,8);c.disk(425,125,5,white);
    for(int i=0;i<9;i++){
        c.line(410-i,140+i,369,135+i/2,white,3);
        c.line(410-i,140+i,415-i/2,181,white,3);
    }
    c.line(388,162,368,161,white,5); c.line(388,162,389,182,white,5);
    int pen=400-(Canvas::width("SKYDAR",40)+5*10)/2;
    for(char ch:"SKYDAR"){
        if(!ch) break;
        char glyph[]={ch,0};
        c.text(pen,268,glyph,40,pen<400?white:mint);
        pen+=Canvas::width(glyph,40)+10;
    }
    char label[48];
    std::snprintf(label,sizeof label,"Version %s",version());
    c.center(400,323,label,24,0x9dc4de);
    if(about) c.center(400,371,"Tap anywhere to return",16,mint);
    else {
        c.round(304,375,192,4,2,0x183754);
        c.round(304,375,4+188*ms/duration,4,2,mint);
    }
    c.center(400,417,"Developed by Joshua Franklin",24,0xb5cbdd);
}
}

