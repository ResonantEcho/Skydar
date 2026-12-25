#pragma once
#include "hd.h"
#include <cstdlib>

namespace skydar {
enum Page { Radar, Weather, Week, Air, Pages };
struct Day { const char* name; int high,low,rain; };
struct Station {
    Instrument radar;
    Page page=Radar;
    int day=0;
    static constexpr Day days[]={
        {"Mon",65,42,0},{"Tue",66,46,10},{"Wed",61,45,40},{"Thu",56,40,80},
        {"Fri",59,41,25},{"Sat",63,43,5},{"Sun",67,46,0}
    };
    void release(int x,int y,int u,int v) {
        if(x<0 || u<0 || x>=800 || u>=800 || y<0 || v<0 || y>=480 || v>=480) return;
        int dx=u-x,dy=v-y;
        if(std::abs(dx)>=64 && std::abs(dx)>std::abs(dy)*2) {
            page=Page((int(page)+Pages+(dx<0?1:-1))%Pages);
            return;
        }
        if(std::abs(dx)>14 || std::abs(dy)>14) return;
        if(page==Radar) {
            if(u>=480 && v>=300 && v<350) page=Weather;
            else radar.tap(u,v);
        } else if(v>=410) page=Page(u/200);
        else if(page==Week && u>=15 && u<785 && v>=100 && v<335) day=(u-15)/110;
    }
};

template<class C> void render(C& c,const Station& s,int angle) {
    if(s.page==Radar) { paint(c,s.radar,angle); return; }
    constexpr unsigned bg=0x07161e, panel=0x102b37, mint=0x58edbb, dim=0xa1c1ce;
    constexpr unsigned ink=0xe0f3f6, gold=0xffc466, blue=0x68ceff;
    const char* tabs[]={"Radar","Weather","7 days","Air quality"};
    c.box(0,0,800,480,bg);
    c.text(28,24,"SKYDAR",20,mint);
    c.text(162,24,tabs[s.page],20,ink);
    c.text(580,26,"SIMULATED DATA",16,gold);
    c.line(24,70,776,70,panel,2);
    for(int i=0;i<4;i++) {
        c.box(200*i,410,200,70,i==s.page?mint:panel);
        c.text(200*i+40,433,tabs[i],20,i==s.page?bg:ink);
    }
    if(s.page==Weather) {
        c.circle(158,177,43,gold,5);
        for(int i=0;i<12;i++) {
            float a=i*0.52359878f;
            c.line(158+54*std::cos(a),177+54*std::sin(a),
                   158+70*std::cos(a),177+70*std::sin(a),gold,4);
        }
        c.text(90,270,"62 F   Clear",28,ink);
        c.text(90,324,"Feels like 61 F",20,dim);
        const char* fields[]={"High / low","Humidity","Wind","Pressure","Visibility","Sunset"};
        const char* values[]={"65 / 42 F","53%","NW  8 mph","30.08 inHg","10 mi","5:12 PM"};
        for(int i=0;i<6;i++) {
            int x=340+i%2*220,y=96+i/2*100;
            c.box(x,y,204,87,panel);
            c.text(x+16,y+10,fields[i],16,dim);
            c.text(x+16,y+44,values[i],20,ink);
        }
    } else if(s.page==Week) {
        char b[68];
        for(int i=0;i<7;i++) {
            const auto& d=s.days[i];
            int x=15+i*110;
            c.box(x,100,104,235,i==s.day?0x1b4452:panel);
            c.text(x+26,115,d.name,20,ink);
            int top=280-(d.high-35)*4,bottom=280-(d.low-35)*4;
            c.line(x+52,top,x+52,bottom,blue,7);
            c.line(x+52,top,x+52,(top+bottom)/2,gold,7);
            std::snprintf(b,sizeof b,"%d",d.high);
            c.text(x+39,top-25,b,16,gold);
            std::snprintf(b,sizeof b,"%d",d.low);
            c.text(x+39,bottom+8,b,16,blue);
            std::snprintf(b,sizeof b,"%d%%",d.rain);
            c.text(x+32,303,b,16,mint);
        }
        const auto& d=s.days[s.day];
        std::snprintf(b,sizeof b,"%s      High %d F     Low %d F     Rain chance %d%%",d.name,d.high,d.low,d.rain);
        c.text(35,358,b,20,ink);
    } else {
        c.circle(180,235,122,panel,16);
        c.circle(180,235,104,mint,3);
        c.text(144,166,"US AQI",16,dim);
        c.text(161,218,"38",28,ink);
        c.text(152,270,"Good",20,mint);
        c.text(355,116,"Fine particles",20,dim);
        c.text(355,153,"PM2.5     6.8 ug/m3",28,ink);
        c.line(355,217,755,217,panel,2);
        c.text(355,245,"Ozone",20,dim);
        c.text(355,282,"31 ppb",28,ink);
    }
}
}
