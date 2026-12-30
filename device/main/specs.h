#pragma once
#include "canvas.h"
#include "station.h"
#include "visuals.h"
#include <cstring>

namespace specs {
// Manufacturer reference configurations, never flight telemetry. See docs/AIRCRAFT.md.
struct Model {
    const char *code,*name,*seats,*length,*span,*weight,*range,*engines;
    const char *fuel=nullptr,*cruise=nullptr;
};
inline constexpr Model models[]={
    {"B737","Boeing 737-700","149","33.6 m","35.8 m","154,500 lb","2,900 NM","2 x CFM56-7B"},
    {"B738","Boeing 737-800","189","39.5 m","35.8 m","174,200 lb","2,800 NM","2 x CFM56-7B"},
    {"B739","Boeing 737-900","220","42.1 m","35.8 m","187,700 lb","2,700 NM","2 x CFM56-7B"},
    {"B38M","Boeing 737 MAX 8","210","39.5 m","35.9 m","182,200 lb","3,500 NM","2 x LEAP-1B"},
    {"B39M","Boeing 737 MAX 9","220","42.1 m","35.9 m","194,700 lb","3,300 NM","2 x LEAP-1B"},
    {"A319","Airbus A319","156","33.84 m","35.8 m","75.5 t","3,750 NM","2 x turbofan"},
    {"A320","Airbus A320","180","37.57 m","35.8 m","78 t","3,350 NM","2 x turbofan"},
    {"A321","Airbus A321","220","44.51 m","35.8 m","93.5 t","3,200 NM","2 x turbofan"},
    {"A19N","Airbus A319neo","160","33.84 m","35.8 m","75.5 t","3,750 NM","2 x LEAP-1A or GTF"},
    {"A20N","Airbus A320neo","194","37.57 m","35.8 m","79 t","3,400 NM","2 x LEAP-1A or GTF","7,060 US gal"},
    {"A21N","Airbus A321neo","244","44.51 m","35.8 m","101 t","4,700 NM","2 x LEAP-1A or GTF"},
    {"C172","Cessna Skyhawk","4 incl. pilot","8.3 m","11 m","2,550 lb","640 NM","1 x IO-360-L2A / 180 hp","53 US gal usable","124 kt TAS"}
};
inline const Model* find(const char* code) {
    for(const auto& m:models) if(!std::strcmp(m.code,code)) return &m;
    return nullptr;
}
inline const Model* selected(const skydar::Instrument& r) {
    int i=skydar::hdSelected(r.f,r.key);
    return i<0?nullptr:find(r.f.targets[i].typeCode);
}
inline void draw(Canvas& c,const Model& m) {
    using namespace sky;
    c.box(0,0,800,480,bg);
    c.round(16,12,122,50,12,aqua);
    c.center(77,27,"< Radar",16,bg);
    c.text(160,22,m.name,24,ice);
    c.text(700,22,m.code,24,aqua);
    c.text(22,79,"Model reference   /   Capacity and limits vary by configuration",16,muted);
    const char* labels[]={"Max seats","Max takeoff weight","Range up to","Length","Wingspan","Max cruise","Engines","Fuel capacity"};
    const char* values[]={m.seats,m.weight,m.range,m.length,m.span,m.cruise,m.engines,m.fuel};
    for(int i=0;i<8;i++) {
        int x=i<6?18+257*(i%3):18+(i-6)*404,y=116+104*(i/3);
        int w=i<6?249:i==6?396:359;
        c.round(x,y,w,95,14,0x152942);
        c.text(x+16,y+14,labels[i],16,muted);
        c.text(x+16,y+43,values[i]?values[i]:"N/A",24,values[i]?ice:muted);
    }
    c.center(400,441,"Actual passengers, weight and fuel on board are unknown.",16,gold);
}
}
