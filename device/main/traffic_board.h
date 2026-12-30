#pragma once
#include "canvas.h"
#include "station.h"
#include "visuals.h"

namespace board {
constexpr int rows=6, top=96, height=53;
inline int lastPage(int count) {return count ? (count-1)/rows : 0;}

inline void draw(Canvas& c,const skydar::Instrument& radar,int page,const char* status,bool online) {
    using namespace sky;
    const auto& f=radar.f;
    const unsigned paper=c.night?bg:0xe9f0f5, card=c.night?0x142945:0xffffff;
    const unsigned ink=c.night?ice:0x102338, accent=c.night?aqua:0x1458b9;
    char buf[64];
    c.box(0,0,800,480,paper);
    c.box(0,0,800,62,bg);
    c.round(12,7,112,48,12,aqua);
    c.center(68,21,"< Radar",16,bg);
    c.text(145,17,"Traffic board",24,ice);
    std::snprintf(buf,sizeof buf,"%d tracks    /    %.1f mi",f.count,miles(f.rangeNm));
    c.text(358,22,buf,16,muted);
    if(f.snapshotAge>=0) {
        std::snprintf(buf,sizeof buf,"%s%d s ago",online?"":"Offline  /  ",f.snapshotAge);
        c.text(777-c.width(buf,16),22,buf,16,online && f.snapshotAge<=180?aqua:gold);
    }
    const int columns[]={60,217,328,467,588,694};
    const char* labels[]={"FLIGHT","TYPE","ALT (FT)","GS (MPH)","MI","TRACK"};
    for(int i=0;i<6;i++) c.text(columns[i],70,labels[i],16,ink);
    int selected=skydar::hdSelected(f,radar.key);
    for(int row=0;row<rows;row++) {
        int idx=page*rows+row;
        if(idx>=f.count) break;
        const auto& a=f.targets[idx];
        int y=top+height*row;
        bool on=idx==selected;
        unsigned fg=on?ice:ink;
        c.round(10,y,780,height-4,9,on?0x1458b9:card);
        plane(c,34,y+24,a.heading,a.ageSec>180?coral:on?gold:accent);
        auto cell=[&](int i,const char* value){
            int size=c.width(value,24)>columns[i+1]-columns[i]-9?16:24;
            c.text(columns[i],y+(size==24?11:15),value,size,fg);
        };
        cell(0,a.callsign);
        cell(1,*a.typeCode?a.typeCode:"N/A");
        std::snprintf(buf,sizeof buf,"%d",a.altitudeFt); cell(2,buf);
        if(a.groundSpeedMph>=0) {std::snprintf(buf,sizeof buf,"%d",a.groundSpeedMph);cell(3,buf);}
        else cell(3,"N/A");
        std::snprintf(buf,sizeof buf,"%.1f",miles(a.distanceNm)); cell(4,buf);
        // The embedded font is ASCII-only. Draw the degree mark separately.
        std::snprintf(buf,sizeof buf,"%03d",int(a.heading));
        c.text(columns[5],y+11,buf,24,fg);
        c.circle(columns[5]+c.width(buf,24)+5,y+17,3,fg,2);
    }
    if(!f.count) c.center(400,232,status?status:"No tracks in range",24,ink);
    c.box(0,414,800,66,bg);
    if(page>0) {
        c.round(12,422,148,50,12,0x254263);
        c.center(86,437,"< Previous",16,ice);
    }
    if(page<lastPage(f.count)) {
        c.round(640,422,148,50,12,0x254263);
        c.center(714,437,"Next >",16,ice);
    }
    if(f.count) {
        std::snprintf(buf,sizeof buf,"Tap a flight for radar    /    Page %d of %d",page+1,lastPage(f.count)+1);
        c.center(400,424,buf,16,ice);
    }
    c.center(400,450,"ADSB.lol / ODbL",16,muted);
}
}
