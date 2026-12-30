#pragma once
#include "specs.h"

namespace spotlight {
inline const char* category(const char* code) {
    if(code[0]=='A') {
        const char* classes[]={"Unknown","Light","Small","Large","High vortex","Heavy","High performance","Rotorcraft"};
        if(code[1]>='1' && code[1]<='7') return classes[code[1]-'0'];
    }
    if(!std::strcmp(code,"B1")) return "Glider";
    if(!std::strcmp(code,"B2")) return "Lighter than air";
    if(!std::strcmp(code,"B4")) return "Ultralight";
    if(!std::strcmp(code,"B6")) return "Unmanned";
    return "Unknown";
}

inline void draw(Canvas& c,const skydar::Instrument& radar,const char* source,bool online) {
    using namespace sky;
    c.box(0,0,800,480,bg);
    glass(c,14,12,124,48,12,0x2e827c);
    c.center(76,25,"< Radar",18,aqua);
    c.text(161,21,"Aircraft Spotlight",24,ice);
    c.center(400,450,source,16,muted);
    int i=skydar::hdSelected(radar.f,radar.key);
    if(i<0) {
        c.center(400,200,"Aircraft no longer in view",24,ice);
        c.center(400,247,"Return to Radar to select another aircraft.",16,muted);
        return;
    }
    const auto& t=radar.f.targets[i];
    const auto* model=specs::find(t.typeCode);
    if(model) {
        glass(c,611,12,174,48,12,0x287f77,0x174e51,0x153739);
        c.center(698,25,"Model specs  >",18,aqua);
    }
    glass(c,14,76,292,354,15);
    c.center(160,94,t.callsign,24,gold);
    c.center(160,129,model?model->name:*t.typeCode?t.typeCode:"Model unavailable",18,ice);
    c.disk(160,254,78,0x102233);
    for(int n=0;n<360;n+=10) {
        float x=std::sin(n*rad),y=-std::cos(n*rad);
        int r=n%30?73:67;
        c.line(160+r*x,254+r*y,160+77*x,254+77*y,n%30?0x35526a:aqua,2);
    }
    c.circle(160,254,79,0x408887,1);
    c.center(160,154,"N",16,aqua);
    c.center(160,336,"S",16,muted);
    c.center(65,245,"W",16,muted);
    c.center(255,245,"E",16,muted);
    c.line(160,254,160+62*std::sin(t.heading*rad),254-62*std::cos(t.heading*rad),aqua,2);
    c.disk(160,254,24,0x20384b);
    plane(c,160,254,t.heading,gold);
    c.center(160,369,category(t.category),18,ice);
    char buf[52];
    std::snprintf(buf,sizeof buf,"%s%s",t.military?"MILITARY   /   ":"",t.identity);
    c.center(160,397,buf,17,t.military?gold:muted);
    auto card=[&](int k,const char* label,const char* value,unsigned color){
        int x=318+(k%2)*238,y=76+(k/2)*91;
        glass(c,x,y,228,81,12);
        c.text(x+14,y+11,label,16,muted);
        c.text(x+14,y+39,value,21,color);
    };
    card(0,"Registration",*t.registration?t.registration:"N/A",ice);
    card(1,"Type code",*t.typeCode?t.typeCode:"N/A",ice);
    std::snprintf(buf,sizeof buf,"%d ft",t.altitudeFt);
    card(2,"Altitude",buf,ice);
    int rate=t.verticalFpm;
    if(rate==99999) card(3,"Vertical speed","N/A",muted);
    else {
        std::snprintf(buf,sizeof buf,"%+d ft/min",rate);
        card(3,rate>0?"Climbing":rate<0?"Descending":"Level",rate?buf:"0 ft/min",aqua);
    }
    std::snprintf(buf,sizeof buf,"%d mph",t.groundSpeedMph);
    card(4,"Ground speed",t.groundSpeedMph<0?"N/A":buf,ice);
    std::snprintf(buf,sizeof buf,"%.1f mi",miles(t.distanceNm));
    card(5,"Distance",buf,ice);
    std::snprintf(buf,sizeof buf,"%03d deg",int(t.heading)%360);
    card(6,"Track",buf,ice);
    std::snprintf(buf,sizeof buf,"%.0f s ago",t.ageSec);
    card(7,online?"Position":"Offline position",buf,!online||t.ageSec>180?gold:aqua);
}
}
