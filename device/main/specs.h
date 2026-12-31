#pragma once
#include "canvas.h"
#include "airframe.h"
#include "type_names.h"
#include "station.h"
#include "visuals.h"
#include <cstring>

namespace specs {
// Manufacturer reference configurations, never flight telemetry. See docs/AIRCRAFT.md.
struct Model {
    const char *code,*name,*seats,*length,*span,*weight,*range,*engines,*engineFamily;
    const char *capacityLabel="Max seats", *rangeLabel="Range up to", *note=nullptr, *spanLabel="Wingspan";
};
inline constexpr Model models[]={
    {"C17","Boeing C-17","102","174 ft","169.8 ft","585,000 lb","2,762 mi","4 turbofans","Pratt & Whitney F117-PW-100","Troop capacity","Loaded range","C-17 Globemaster III / Unrefueled with 164,900 lb of cargo"},
    {"C5M","Lockheed C-5M","7","247.8 ft","222.8 ft","840,000 lb","5,524 mi","4 turbofans","General Electric F138-GE-100","Crew","Loaded range","C-5M Super Galaxy / Unrefueled with 120,000 lb of cargo"},
    {"C130","Lockheed C-130","5","97.8 ft","132.6 ft","155,000 lb","1,208 mi","4 turboprops","Allison T56-A-15","Crew","Loaded range","C-130H Hercules example / With 36,500 lb of cargo"},
    {"C30J","Lockheed C-130J","3","97.8 ft","132.6 ft","164,000 lb","2,071 mi","4 turboprops","Rolls-Royce AE 2100D3","Crew","Loaded range","C-130J Super Hercules / Short body with 34,000 lb of cargo"},
    {"K35R","Boeing KC-135R","3","136.3 ft","130.8 ft","322,500 lb","11,015 mi","4 turbofans","CFM International CFM56","Crew","Ferry range","KC-135R Stratotanker / Ferry configuration"},
    {"K46A","Boeing KC-46A","58","159.2 ft","156.1 ft","415,000 lb","7,350 mi","2 turbofans","Pratt & Whitney PW4062","Passengers","Published range","KC-46A Pegasus / Passenger and cargo layouts vary"},
    {"F15","F-15 Eagle","1","63.8 ft","42.8 ft","68,000 lb","3,450 mi","2 turbofans","Pratt & Whitney F100","Crew","Ferry range","F-15C example / Conformal tanks and three external tanks"},
    {"F16","F-16 Falcon","1","49.4 ft","32.7 ft","37,500 lb","2,002+ mi","1 turbofan","Pratt & Whitney F100 or GE F110","Crew","Ferry range","F-16C Fighting Falcon example / Single-seat configuration"},
    {"F18","F/A-18 family","1","56.0 ft","40.4 ft","51,900 lb","1,779 mi","2 turbofans","General Electric F404-GE-402","Crew","Ferry range","F/A-18C Hornet example / Three external tanks"},
    {"F18H","F/A-18 Hornet","1","56.0 ft","40.4 ft","51,900 lb","1,779 mi","2 turbofans","General Electric F404-GE-402","Crew","Ferry range","F/A-18C Hornet example / Three external tanks"},
    {"F18S","F/A-18E/F or EA-18G","1","60.3 ft","44.9 ft","66,000 lb","1,910 mi","2 turbofans","General Electric F414-GE-400","Crew","Ferry range","F/A-18E Super Hornet example / Three external tanks"},
    {"F22","F-22 Raptor","1","62.1 ft","44.5 ft","83,500 lb","1,850+ mi","2 turbofans","Pratt & Whitney F119-PW-100","Crew","Ferry range","F-22A example / Two external wing tanks"},
    {"F35","F-35 Lightning II","1","51.0 ft","35.0 ft","~70,000 lb","1,350+ mi","1 turbofan","Pratt & Whitney F135-PW-100","Crew","Range","F-35A example / Internal fuel / Weight is approximate"},
    {"H47","Boeing CH-47","3","98.9 ft","60.0 ft","54,000 lb","190 mi","2 turboshafts","Honeywell T55-GA-714A","Min crew","Mission radius","CH-47F Block II Chinook / Length with rotors turning","Rotor dia."},
    {"H60","Sikorsky H-60","4","64.8 ft","53.7 ft","22,000 lb","318 mi","2 turboshafts","General Electric T700-GE-701D","Crew","Cruise range","UH-60M Black Hawk / Length with rotors, 11 troop seats","Rotor dia."},
    {"H64","Boeing AH-64","2","48.2 ft","48.0 ft","23,000 lb","299 mi","2 turboshafts","General Electric T700-GE-701D","Crew","Combat range","AH-64E Apache / Army family range, Boeing airframe length","Rotor dia."},
    {"V22","Bell Boeing V-22","4","57.3 ft","38.0 ft","60,500 lb","575 mi","2 turboshafts","Rolls-Royce Liberty AE1107C","Crew","Combat radius","CV-22 Osprey / Self-deployment weight, radius with one aux tank","Rotor dia."},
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
    c.text(158,21,!std::strcmp(m.code,"C17")?"Boeing C-17 Globemaster III":m.name,24,ice);
    glass(c,686,16,98,42,11,0x337577,0x193c42,0x153037);
    c.center(735,25,m.code,21,aqua);
    c.text(18,76,m.note?m.note:"Model reference   /   Capacity and limits vary by configuration",16,muted);

    // Schematic, not to scale. Dimensions use the matching manufacturer's values.
    glass(c,16,112,252,214,14);
    const bool prop=!std::strcmp(m.code,"C172");
    for(int x=42;x<244;x+=18) c.box(x,128,1,180,0x243649);
    for(int y=134;y<307;y+=18) c.box(34,y,201,1,0x243649);
    airframe::draw(c,139,130,m.code,airframe::shape(m.code));
    c.line(248,130,248,297,rule,1);
    c.line(44,310,234,310,rule,1);
    for(int y:{130,297}) c.line(244,y,252,y,rule,1);
    for(int x:{44,234}) c.line(x,306,x,314,rule,1);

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
    stat(346,134,m.capacityLabel,m.seats);
    stat(600,134,!std::strcmp(m.spanLabel,"Rotor dia.")?"Max gross weight":"Max takeoff weight",m.weight);
    stat(346,246,m.rangeLabel,m.range);
    c.text(552,243,"Length",16,muted);
    c.text(552,282,m.spanLabel,16,muted);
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
