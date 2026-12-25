#pragma once
#include "hd.h"
#include "conditions.h"
#include <cstdlib>

namespace skydar {
enum Page { Radar, Weather, Week, Air, Pages };

struct Station {
    Instrument radar;
    Page page=Radar;
    int day=0;
    bool online=false,failed=false;
    Conditions data=sample;
    int64_t now=0;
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
    const auto& a=s.data;
    char label[80];
    const auto t=s.page==Air?a.airTime:a.weatherTime;
    if(s.online) {
        c.text(316,12,"Modesto / Open-Meteo",16,dim);
        c.text(316,38,s.page==Air?"CAMS ENSEMBLE / model":"Forecast model",16,dim);
        if(t && s.now>=t) {
            std::snprintf(label,sizeof label,"%d min old",int((s.now-t)/60));
            c.text(640,24,label,16,gold);
        }
    } else c.text(580,26,"SIMULATED DATA",16,gold);
    c.line(24,70,776,70,panel,2);
    for(int i=0;i<4;i++) {
        c.box(200*i,410,200,70,i==s.page?mint:panel);
        c.text(200*i+40,433,tabs[i],20,i==s.page?bg:ink);
    }
    if(s.online && (!t || s.now<t-300 || s.now-t>(s.page==Air?10800:3600))) {
        c.text(120,202,s.failed?"Network setup failed":t?"Data expired":"Waiting for data",28,gold);
        c.text(120,260,s.failed?"Check configuration and restart.":"Check Wi-Fi and time sync. Retrying automatically.",16,dim);
        return;
    }
    if(s.page==Weather) {
        std::snprintf(label,sizeof label,"%d F",a.temp);
        c.circle(154,184,82,blue,4);
        c.text(106,167,label,28,ink);
        c.text(52,289,condition(a.code),28,ink);
        std::snprintf(label,sizeof label,"Feels like %d F",a.feels);
        c.text(52,339,label,20,dim);
        const char* fields[]={"High / low","Humidity","Wind","Pressure","Rain chance","Tomorrow"};
        char values[6][32];
        std::snprintf(values[0],32,"%d / %d F",a.days[0].high,a.days[0].low);
        std::snprintf(values[1],32,"%d%%",a.humidity);
        std::snprintf(values[2],32,"%d mph",a.wind);
        std::snprintf(values[3],32,"%d hPa",a.pressure);
        std::snprintf(values[4],32,"%d%%",a.days[0].rain);
        std::snprintf(values[5],32,"%d / %d F",a.days[1].high,a.days[1].low);
        for(int i=0;i<6;i++) {
            int x=340+i%2*220,y=96+i/2*100;
            c.box(x,y,204,87,panel);
            c.text(x+16,y+10,fields[i],16,dim);
            c.text(x+16,y+44,values[i],20,ink);
        }
    } else if(s.page==Week) {
        char b[68];
        int lo=a.days[0].low,hi=a.days[0].high;
        for(const auto& d:a.days) { if(d.low<lo) lo=d.low; if(d.high>hi) hi=d.high; }
        auto y=[&](int temp){return 255-(temp-lo)*80/(hi-lo+1);};
        for(int i=0;i<7;i++) {
            const auto& d=a.days[i];
            int x=15+i*110;
            c.box(x,100,104,235,i==s.day?0x1b4452:panel);
            c.text(x+26,115,d.name,20,ink);
            int top=y(d.high),bottom=y(d.low);
            c.line(x+52,top,x+52,bottom,blue,7);
            c.line(x+52,top,x+52,(top+bottom)/2,gold,7);
            std::snprintf(b,sizeof b,"%d",d.high);
            c.text(x+39,top-25,b,16,gold);
            std::snprintf(b,sizeof b,"%d",d.low);
            c.text(x+39,bottom+8,b,16,blue);
            std::snprintf(b,sizeof b,"%d%%",d.rain);
            c.text(x+32,303,b,16,mint);
        }
        const auto& d=a.days[s.day];
        std::snprintf(b,sizeof b,"%s      High %d F     Low %d F     Rain chance %d%%",d.name,d.high,d.low,d.rain);
        c.text(35,358,b,20,ink);
    } else {
        c.circle(180,235,122,panel,16);
        constexpr unsigned colors[]={mint,gold,0xff9840,0xff6570,0xce99ff,0xff7599};
        const char* levels[]={"Good","Moderate","Sensitive groups","Unhealthy","Very unhealthy","Hazardous"};
        int k=category(a.aqi);
        c.circle(180,235,104,colors[k],3);
        c.text(144,166,"US AQI",16,dim);
        std::snprintf(label,sizeof label,"%d",a.aqi);
        c.text(151,218,label,28,ink);
        c.text(180-int(std::strlen(levels[k]))*5,270,levels[k],16,colors[k]);
        c.text(355,116,"Fine particles",20,dim);
        std::snprintf(label,sizeof label,"PM2.5   %.1f ug/m3",a.pm);
        c.text(355,153,label,28,ink);
        c.line(355,217,755,217,panel,2);
        c.text(355,245,"Ozone",20,dim);
        std::snprintf(label,sizeof label,"%.1f ug/m3",a.ozone);
        c.text(355,282,label,28,ink);
    }
}
}
