#pragma once
#include "canvas.h"
#include "station.h"
#include "visuals.h"

namespace board {
constexpr int rows=6, top=96, height=53;
inline int lastPage(int count) {return count ? (count-1)/rows : 0;}

// The font is ASCII-only. Rotate a line and two short wings with the track.
inline void arrow(Canvas& c,int x,int y,float heading,unsigned ink) {
    const float a=heading*sky::rad, dx=std::sin(a), dy=-std::cos(a);
    const int tx=x+std::lround(9*dx), ty=y+std::lround(9*dy);
    c.line(2*x-tx,2*y-ty,tx,ty,ink,2);
    for(int side:{-1,1})
        c.line(tx,ty,tx-std::lround(7*dx+side*6*dy),ty-std::lround(7*dy-side*6*dx),ink,2);
}

inline void draw(Canvas& c,const skydar::Instrument& radar,int page,const char* status,bool online,bool personal=false) {
    using namespace sky;
    const auto& f=radar.f;
    char buf[64];
    c.box(0,0,800,480,bg);
    glass(c,12,7,112,48,12,0x286159,0x143e40,0x102d32);
    c.center(68,21,"< Radar",16,aqua);
    c.text(144,16,"Traffic Board",24,ice);
    std::snprintf(buf,sizeof buf,"%d %s  /  %.1f mi",f.count,f.count==1?"track":"tracks",miles(f.rangeNm));
    glass(c,349,13,236,36,10);
    c.center(467,21,buf,17,ice);
    if(f.snapshotAge>=0) {
        std::snprintf(buf,sizeof buf,"%s%ds ago",online?"":"Offline / ",f.snapshotAge);
        c.text(782-c.width(buf,17),21,buf,17,online && f.snapshotAge<=180?aqua:gold);
    }
    glass(c,10,62,780,352,13,0x35485e,0x1b293b,0x111d2b);
    constexpr int type=246, alt=364, speed=494, dist=614, track=698;
    c.text(60,70,"FLIGHT",16,muted);
    c.center(type,70,"TYPE",16,muted);
    c.center(alt,70,"ALT (FT)",16,muted);
    c.center(speed,70,"GS (MPH)",16,muted);
    c.center(dist,70,"MI",16,muted);
    c.center(track+29,70,"TRACK",16,muted);
    const int selected=skydar::hdSelected(f,radar.key);
    for(int row=0;row<rows;row++) {
        const int idx=page*rows+row;
        if(idx>=f.count) break;
        const auto& a=f.targets[idx];
        const int y=top+height*row;
        const bool on=idx==selected;
        if(on) {
            c.round(11,y,778,52,11,0x714f25);
            glass(c,12,y+1,776,50,10,gold,0x403222,0x2b2723);
        } else if(!row || idx-1!=selected) {
            c.box(22,y,756,1,0x334356);
        }
        if(a.military) c.circle(35,y+26,19,gold,2);
        plane(c,35,y+26,a.heading,a.ageSec>180?coral:on?gold:0x76b9f8);
        // Up to 11 characters at 13 px advance, leaving 17 px before the type column.
        c.text(60,y+14,a.callsign,21,ice);
        c.center(type,y+14,*a.typeCode?a.typeCode:"N/A",21,ice);
        auto badge=[&](int x,unsigned line,unsigned fill){
            glass(c,x-55,y+9,110,34,8,on?0xb37c30:line,on?0x51391e:fill,on?0x362a1c:0x162436);
            c.center(x,y+14,buf,21,ice);
        };
        const int ft=a.altitudeFt;
        if(ft>=1000 || ft<=-1000) std::snprintf(buf,sizeof buf,"%d,%03d",ft/1000,std::abs(ft%1000));
        else std::snprintf(buf,sizeof buf,"%d",ft);
        badge(alt,0x3367a4,0x203d60);
        if(a.groundSpeedMph>=0) std::snprintf(buf,sizeof buf,"%d",a.groundSpeedMph);
        else std::snprintf(buf,sizeof buf,"N/A");
        badge(speed,0x246a66,0x143d40);
        std::snprintf(buf,sizeof buf,"%.1f",miles(a.distanceNm));
        c.center(dist,y+14,buf,21,ice);
        std::snprintf(buf,sizeof buf,"%03d",int(a.heading));
        c.text(track,y+14,buf,21,ice);
        c.circle(track+c.width(buf,21)+4,y+20,3,ice,2);
        arrow(c,766,y+26,a.heading,on?gold:muted);
    }
    if(!f.count) c.center(400,232,status?status:"No tracks in range",24,ice);
    if(page>0) {
        glass(c,12,422,148,50,12);
        c.center(86,437,"< Previous",16,ice);
    }
    if(page<lastPage(f.count)) {
        glass(c,640,422,148,50,12);
        c.center(714,437,"Next >",16,ice);
    }
    if(f.count) {
        std::snprintf(buf,sizeof buf,"Tap a flight for radar    /    Page %d of %d",page+1,lastPage(f.count)+1);
        c.center(400,424,buf,16,ice);
    }
    c.center(400,450,personal?"https://adsb.fi/":"ADSB.lol / ODbL",16,muted);
}
}
