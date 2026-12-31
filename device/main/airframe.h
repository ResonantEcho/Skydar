#pragma once
#include "station.h"
#include "visuals.h"
#include <cstring>

// Original, schematic plan views. Coordinates are relative to the nose.
namespace airframe {
enum Shape { Transport, Hercules, Tanker, Fighter, Rotor, Tandem, Tilt, Prop, Four, Twin, Generic };
inline Shape shape(const char* code,const char* category="") {
    auto is=[&](const char* s){return !std::strcmp(code,s);};
    if(is("C17")||is("C5M")) return Transport;
    if(is("C130")||is("C30J")) return Hercules;
    if(is("K35R")||is("K46A")) return Tanker;
    if(is("F15")||is("F16")||is("F18")||is("F18H")||is("F18S")||is("F22")||is("F35")) return Fighter;
    if(is("H47")) return Tandem;
    if(is("V22")) return Tilt;
    if(is("H60")||is("H64")||is("AS50")||is("B06")||is("B407")||is("B412")||
       is("B429")||is("B505")||is("EC35")||is("R22")||is("R44")||is("R66")) return Rotor;
    if(is("C172")||is("C150")||is("C152")||is("C177")||is("C182")||is("C206")||
       is("C208")||is("C210")||is("PA28")||is("SR22")) return Prop;
    if(is("B744")||is("B748")||is("A343")||is("A346")||is("A388")) return Four;
    if(is("B38M")||is("B39M")||is("B37M")||is("B3XM")||(code[0]=='B' && code[1]=='7') || (code[0]=='A' && (code[1]=='3'||code[1]=='2'||code[1]=='1'))) return Twin;
    return !std::strcmp(category,"A7")?Rotor:Generic;
}
inline const char* role(Shape s) {
    switch(s) {
        case Transport: case Hercules: return "Airlifter";
        case Tanker: return "Aerial tanker";
        case Fighter: return "Tactical jet";
        case Rotor: case Tandem: return "Rotorcraft";
        case Tilt: return "Tiltrotor";
        case Prop: return "Single-engine prop";
        case Four: case Twin: return "Jet aircraft";
        default: return "Aircraft";
    }
}
inline void draw(Canvas& c,int cx,int y,const char* code,Shape s) {
    using namespace sky;
    constexpr unsigned shade=0x193e53, seam=0x407089, rim=0x73baff;
    const bool cargo=s==Transport||s==Hercules;
    const bool heli=s==Rotor||s==Tandem;
    const bool jet=s==Fighter;
    const bool straight=s==Hercules||s==Prop||s==Tilt;
    const bool four=s==Transport||s==Four||s==Hercules||!std::strcmp(code,"K35R");
    const bool single=!std::strcmp(code,"F16")||!std::strcmp(code,"F35");
    const int w=cargo?14:heli?13:jet?9:10;
    auto rotor=[&](int x,int v,int r){
        c.circle(x,y+v,r,0x385d77,1);
        for(int k=0;k<4;k++) {
            float a=(k*90+25)*rad;
            c.line(x,y+v,x+int(r*std::cos(a)),y+v+int(r*std::sin(a)),aqua,3);
        }
        c.disk(x,y+v,5,ice); c.disk(x,y+v,3,blue);
    };
    for(int sign:{-1,1}) {
        auto stroke=[&](int x,int v,int u,int b,unsigned ink,int width=2) {
            c.line(cx+sign*x,y+v,cx+sign*u,y+b,ink,width);
        };
        if(jet) {
            int tip=single?52:61;
            stroke(7,35,18,53,aqua); stroke(18,53,20,66,aqua);
            stroke(20,66,tip,103,aqua); stroke(tip,103,tip,112,rim);
            stroke(tip,112,15,115,rim); stroke(15,115,14,139,rim);
            stroke(13,130,35,151,gold);stroke(35,151,33,158,gold);
            stroke(33,158,9,153,gold); stroke(8,85,tip-7,108,seam);
            stroke(13,57,13,130,seam);stroke(15,118,22,144,rim,3);
            stroke(0,3,8,29,aqua); stroke(8,29,8,80,aqua);
            c.round(cx+(single?0:sign*7)-5,y+145,11,19,3,rim);
            c.round(cx+(single?0:sign*7)-3,y+147,7,16,2,shade);
            continue;
        }
        if(!heli) {
            int lead=straight?55:cargo?54:60,tip=straight?61:cargo?94:104;
            for(int x=w;x<=90;x++) {
                int v=lead+(tip-lead)*(x-w)/(90-w);
                stroke(x,v,x,v+28-(x-w)*20/(90-w),shade,1);
            }
            stroke(w,lead,90,tip,aqua);stroke(90,tip,90,tip+8,rim);
            stroke(90,tip+8,30,lead+30,rim); stroke(30,lead+30,w,lead+29,rim);
            stroke(w,lead+21,85,tip+5,seam,1);
            if(!straight) stroke(90,tip,91,tip-6,gold);
            if(s==Prop) stroke(0,2,27,2,gold);
            if(s!=Prop && s!=Generic && s!=Tilt) for(int n=0;n<(four?2:1);n++) {
                int x=n?61:33,v=lead+(tip-lead)*(x-w)/(90-w)-13;
                c.round(cx+sign*x-6,y+v,13,23,5,rim);
                c.round(cx+sign*x-4,y+v+2,9,19,4,shade);
                stroke(x-4,v+5,x+4,v+5,ice,1);
                if(s==Hercules) stroke(x-12,v,x+12,v,gold);
            }
        }
        int top=heli?22:0;
        stroke(0,top,7,top+5,aqua); stroke(7,top+5,w,top+18,aqua);
        stroke(w,top+18,w,heli?83:102,aqua);
        stroke(w,heli?83:102,4,144,rim);stroke(4,144,0,164,rim);
        stroke(0,top+14,w-3,top+18,ice,3);
        stroke(w-3,top+23,w-3,79,seam,1);
        if(cargo) {stroke(w+1,83,w+5,89,rim);stroke(w+5,89,w+5,105,rim);stroke(w+5,105,w-2,118,rim);}
        if(s!=Tandem) {
            int tip=heli?18:34;
            stroke(5,133,tip,146,gold);stroke(tip,146,tip,154,gold);stroke(tip,154,3,150,gold);
        }
        if(s==Tilt) rotor(cx+sign*74,63,30);
    }
    if(jet) {c.round(cx-5,y+30,11,30,5,ice);c.round(cx-3,y+33,7,23,3,blue);}
    else c.line(cx,y+120,cx,y+164,seam,2);
    if(s==Tandem){rotor(cx,44,43);rotor(cx,125,43);}
    if(s==Rotor) rotor(cx,65,64);
}
}
