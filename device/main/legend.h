#pragma once
#include "visuals.h"
namespace legend {
inline void draw(Canvas& c) {
    using namespace sky;
    c.box(0,0,800,480,bg);
    brand(c,37,35);
    c.text(225,22,"Radar legend",24,ice);
    c.text(38,88,"ALTITUDE",16,aqua);
    c.text(424,88,"STATUS",16,0xffbe63);
    const char* titles[]={"Teal","Blue","Violet","Selected","Stale position","Military"};
    const char* details[]={"Below 10,000 ft","10,000 to 29,999 ft","30,000 ft and above",
                           "Amber ring and callsign","Over 3 minutes old","Reported by the provider"};
    for(int i=0;i<6;i++) {
        int x=22+(i/3)*386,y=118+(i%3)*92;
        unsigned color=i==3?gold:i==4?coral:altitudeColor((i%3)*15000);
        glass(c,x,y,370,82,14,Canvas::mix(0x1a3148,color,1,3),Canvas::mix(0x16263a,color,1,9),0x122032);
        if(i==3) c.circle(x+42,y+41,22,gold,2);
        if(i==5) militaryMark(c,x+42,y+41);
        plane(c,x+42,y+41,38,color);
        if(i==4) c.line(x+30,y+53,x+54,y+29,coral,2);
        c.text(x+82,y+13,titles[i],24,i==5?gold:color);
        c.text(x+82,y+48,details[i],16,ice);
    }
    c.center(400,406,"Amber corners mark military aircraft at any altitude.",16,muted);
    c.center(400,444,"Tap anywhere to return",18,aqua);
}
}
