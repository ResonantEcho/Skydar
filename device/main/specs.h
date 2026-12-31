#pragma once
#include "canvas.h"
#include "type_names.h"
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
inline const char* nameFor(const char* code) {
    if(!code || !*code) return "Model unavailable";
    if(const auto* spec=find(code)) return spec->name;
    if(const char* name=types::lookup(code)) return name;
    return "Unknown model";
}
inline const Model* selected(const skydar::Instrument& r) {
    int i=skydar::hdSelected(r.f,r.key);
    return i<0?nullptr:find(r.f.targets[i].typeCode);
}
inline void draw(Canvas& c,const Model& m) {
    using namespace sky;
    constexpr unsigned edge=0x40566c,rule=0x8fa6ba;
    c.gradient(0,0,800,480,0,0x142233,bg);
    glass(c,16,12,122,50,12,0x2e827c);
    c.line(37,37,44,30,aqua,2); c.line(37,37,44,44,aqua,2);
    c.center(85,26,"Radar",18,ice);
    c.text(158,21,m.name,24,ice);
    glass(c,686,16,98,42,11,0x337577,0x193c42,0x153037);
    c.center(735,25,m.code,21,aqua);
    c.text(18,76,"Model reference   /   Capacity and limits vary by configuration",16,muted);

    // Schematic, not to scale. Dimensions use the matching manufacturer's values.
    glass(c,16,112,252,214,14);
    constexpr int cx=132;
    const bool prop=!std::strcmp(m.code,"C172");
    const int nose=prop?146:129, tail=prop?285:296;
    for(int x=42;x<244;x+=18) c.box(x,128,1,180,0x243649);
    for(int y=134;y<307;y+=18) c.box(34,y,201,1,0x243649);
    c.line(232,nose,232,tail,rule,1);
    c.line(42,310,222,310,rule,1);
    for(int s:{-1,1}) {
        const int tip=cx+s*90;
        c.line(tip,305,tip,315,rule,1);
        const int tick=s<0?nose:tail;
        c.line(227,tick,237,tick,rule,1);
        auto stroke=[&](int x,int y,int u,int v,unsigned ink,int w=2) {
            c.line(cx+s*x,y,cx+s*u,v,ink,w);
        };
        if(prop) {
            stroke(0,nose,26,nose,aqua);
            stroke(9,184,88,184,aqua);
            stroke(88,184,90,195,blue);
            stroke(90,195,9,205,blue);
            stroke(11,191,86,191,edge,3);
            stroke(5,264,31,269,gold);
            stroke(31,269,31,278,gold);
            stroke(31,278,4,278,gold);
        } else {
            c.round(cx+s*34-6,188,13,25,5,aqua);
            c.round(cx+s*34-4,191,9,19,4,0x203950);
            stroke(9,189,90,232,aqua);
            stroke(90,232,90,239,blue);
            stroke(90,239,30,222,blue);
            stroke(30,222,9,222,blue);
            stroke(11,211,83,235,edge,3);
            stroke(5,267,32,284,gold);
            stroke(32,284,32,291,gold);
            stroke(32,291,4,282,gold);
            for(int y=161;y<259;y+=6) stroke(6,y,6,y+1,rule,1);
        }
        stroke(0,nose+2,6,nose+6,aqua);
        stroke(6,nose+6,10,nose+20,aqua);
        stroke(10,nose+20,10,222,aqua);
        stroke(10,222,4,tail-13,blue);
        stroke(4,tail-13,0,tail,gold);
        stroke(0,nose+16,6,nose+19,ice);
    }
    c.line(cx,tail-29,cx,tail,rule,2);

    glass(c,280,112,244,102,14);
    glass(c,536,112,248,102,14);
    glass(c,280,224,244,102,14);
    glass(c,536,224,248,102,14);
    // Seat, weight and globe symbols.
    c.disk(306,142,6,aqua);
    c.line(306,155,311,177,aqua,6); c.line(311,177,326,177,blue,6);
    c.line(326,177,331,189,blue,5);
    c.line(297,161,303,186,blue,3); c.line(303,186,319,186,blue,3);
    c.circle(568,151,7,aqua,3);
    c.gradient(554,156,29,27,5,aqua,blue);
    c.center(568,159,"lb",16,bg);
    c.circle(312,275,18,aqua,2);
    c.line(294,275,330,275,blue,2);
    for(int s:{-1,1}) {
        c.line(297,275+s*9,327,275+s*9,blue,1);
        c.line(312,257,312+s*8,275,aqua,1);
        c.line(312,293,312+s*8,275,aqua,1);
    }
    auto stat=[&](int x,int y,const char* label,const char* value) {
        c.text(x,y,label,16,muted);
        c.text(x,y+28,value,c.width(value,21)>164?17:21,ice);
    };
    stat(346,134,"Max seats",m.seats);
    stat(600,134,"Max takeoff weight",m.weight);
    stat(346,246,"Range up to",m.range);
    c.text(552,243,"Length",16,muted);
    c.text(552,282,"Wingspan",16,muted);
    const int dimensionSize=prop?17:21;
    c.text(766-c.width(m.length,dimensionSize),prop?243:239,m.length,dimensionSize,ice);
    c.text(766-c.width(m.span,dimensionSize),prop?282:278,m.span,dimensionSize,ice);
    c.box(552,274,216,1,edge);

    glass(c,16,338,252,89,14);
    glass(c,280,338,504,89,14);
    c.circle(48,382,18,aqua,2);
    for(int i=0;i<10;i++) {
        float a=i*36*rad;
        c.line(48+int(5*std::cos(a)),382+int(5*std::sin(a)),
               48+int(14*std::cos(a+.48f)),382+int(14*std::sin(a+.48f)),blue,2);
    }
    c.disk(48,382,4,aqua);
    stat(81,354,"Engines",m.engines);
    c.text(297,354,"Engine options",16,muted);
    c.text(297,382,m.engineFamily,18,ice);
    c.center(400,445,"Engine options are model examples. Installed engines may vary.",16,muted);
}
}
