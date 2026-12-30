#pragma once
#include "canvas.h"
#include "station.h"
#include "visuals.h"
#include <cstring>

namespace specs {
// Manufacturer reference configurations, never flight telemetry. See docs/AIRCRAFT.md.
struct Model {
    const char *code,*name,*seats,*length,*span,*weight,*range,*engines,*engineFamily;
};
inline constexpr Model models[]={
    {"B737","Boeing 737-700","149","110.2 ft","117.5 ft","154,500 lb","3,337 mi","2 turbofans","CFM International CFM56-7B"},
    {"B738","Boeing 737-800","189","129.6 ft","117.5 ft","174,200 lb","3,222 mi","2 turbofans","CFM International CFM56-7B"},
    {"B739","Boeing 737-900","220","138.1 ft","117.5 ft","187,700 lb","3,107 mi","2 turbofans","CFM International CFM56-7B"},
    {"B38M","Boeing 737 MAX 8","210","129.6 ft","117.8 ft","182,200 lb","4,028 mi","2 turbofans","CFM International LEAP-1B"},
    {"B39M","Boeing 737 MAX 9","220","138.1 ft","117.8 ft","194,700 lb","3,798 mi","2 turbofans","CFM International LEAP-1B"},
    {"A319","Airbus A319","156","111.0 ft","117.5 ft","166,400 lb","4,315 mi","2 turbofans","CFM56 or IAE V2500"},
    {"A320","Airbus A320","180","123.3 ft","117.5 ft","172,000 lb","3,855 mi","2 turbofans","CFM56 or IAE V2500"},
    {"A321","Airbus A321","220","146.0 ft","117.5 ft","206,100 lb","3,682 mi","2 turbofans","CFM56 or IAE V2500"},
    {"A19N","Airbus A319neo","160","111.0 ft","117.5 ft","166,400 lb","4,315 mi","2 turbofans","CFM LEAP-1A or Pratt & Whitney PW1100G-JM"},
    {"A20N","Airbus A320neo","194","123.3 ft","117.5 ft","174,200 lb","3,913 mi","2 turbofans","CFM LEAP-1A or Pratt & Whitney PW1100G-JM"},
    {"A21N","Airbus A321neo","244","146.0 ft","117.5 ft","222,700 lb","5,409 mi","2 turbofans","CFM LEAP-1A or Pratt & Whitney PW1100G-JM"},
    {"C172","Cessna 172 Skyhawk","4 incl. pilot","27 ft 2 in","36 ft 1 in","2,550 lb","736 mi","1 piston","Lycoming IO-360-L2A  /  180 hp"}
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
    const char* labels[]={"Max seats","Max takeoff weight","Range up to","Length","Wingspan","Engines","Engine family / options"};
    const char* values[]={m.seats,m.weight,m.range,m.length,m.span,m.engines,m.engineFamily};
    for(int i=0;i<7;i++) {
        int x=18+257*(i%3),y=116+104*(i/3);
        int w=i==6?763:249;
        c.round(x,y,w,95,14,0x152942);
        c.text(x+16,y+14,labels[i],16,muted);
        c.text(x+16,y+43,values[i],24,i==6?aqua:ice);
    }
    c.center(400,441,"Engine options are model examples. Installed engines may vary.",16,gold);
}
}
