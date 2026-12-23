#pragma once
#include <initializer_list>
#include "p4_model.h"
#include "demo.h"
#include "live_feed.h"
#include <cstdio>
#include <cstring>

namespace skydar {
struct Instrument {
    Frame f{};
    char key[12]="SIM101";
    unsigned seconds=0;
    FeedMode mode=FeedMode::Demo;
    LiveFeed feed{};

    void selectMode(FeedMode next) {
        if(mode==next) return;
        mode=next;
        feed.reset();
        key[0]=0;
        refresh(seconds);
    }
    void acceptLive(const LiveBatch& response,unsigned now) {
        if(mode==FeedMode::Demo) return;
        feed.accept(response,now);
        refresh(now);
    }
    void failLive(unsigned now) {
        if(mode==FeedMode::Demo) return;
        feed.fail();
        refresh(now);
    }

    void refresh(unsigned t) {
        seconds=t;
        if(mode==FeedMode::Demo) simulate(f,t);
        else f=feed.frame(f.rangeNm==25?0:f.rangeNm==100?2:1,t,mode);
        if (hdSelected(f,key)<0) key[0]=0;
    }
    void tap(int x,int y) {
        if(x<0 || x>=800 || y<0 || y>=480) return;
        if(x>=480) {
            if(y<392 || y>=446 || x<500 || x>=788) return;
            if((x-500)%96>=88) return;
            f.rangeNm=25 << ((x-500)/96);
            refresh(seconds);
            return;
        }
        const int i=hdPick(f,x,y);
        std::snprintf(key,sizeof key,"%s",i<0?"":f.targets[i].identity);
    }
};

// Common drawing primitives for LVGL and the desktop preview. Coordinates
// describe the logical landscape screen after the panel rotates.
template<class Canvas> void paint(Canvas& c,const Instrument& ui,int angle) {
    constexpr unsigned sky=0x07161e, side=0x10242e, grid=0x24505a, white=0xe0f3f6;
    constexpr unsigned dim=0x99b8c4, green=0x58edbb, blue=0x68ceff, amber=0xffc466;
    auto& f=ui.f;
    int selected=hdSelected(f,ui.key);
    char b[64];
    c.box(0,0,480,480,sky);
    c.box(480,0,320,480,side);
    for(int r:{70,140,210}) c.circle(240,240,r,grid,2);
    c.line(30,240,450,240,grid,1);
    c.line(240,30,240,450,grid,1);
    constexpr float rad=0.01745329252f;
    for(int d=0;d<360;d+=5) {
        float dx=std::sin(d*rad),dy=-std::cos(d*rad);
        int n=d%30?206:200;
        c.line(240+n*dx,240+n*dy,240+210*dx,240+210*dy,d%30?grid:dim,2);
    }
    c.line(240,240,240+209*std::sin(angle*rad),240-209*std::cos(angle*rad),0x277967,2);
    c.circle(240,240,5,white,2);
    c.text(233,5,"N",16,white);
    c.text(233,457,"S",16,dim);
    c.text(6,230,"W",16,dim);
    c.text(458,230,"E",16,dim);
    c.text(18,17,"SKYDAR",20,white);
    const char* status=ui.mode==FeedMode::Demo?"DEMO":
        f.offline?(ui.feed.status()==LinkState::Waiting?"WAIT":"OFFLINE"):
        f.snapshot?"SNAPSHOT":"LIVE";
    c.text(ui.mode==FeedMode::Demo?400:350,18,status,16,ui.mode==FeedMode::Demo || f.offline || f.snapshot?amber:green);
    int stale=0;
    for(int i=0;i<f.count;i++) {
        const auto& a=f.targets[i];
        int x=a.x, y=a.y;
        bool old=a.ageSec>30 || f.offline;
        stale+=old;
        unsigned ink=old?amber:(i==selected?blue:green);
        float dx=std::sin(a.heading*rad),dy=-std::cos(a.heading*rad);
        auto stroke=[&](int u,int v,int p,int q) {
            c.line(x+u*dx-v*dy,y+u*dy+v*dx,x+p*dx-q*dy,y+p*dy+q*dx,ink,3);
        };
        stroke(13,0,-11,0); stroke(5,0,-3,11); stroke(5,0,-3,-11); stroke(-9,-4,-9,4);
        if(i==selected) c.circle(x,y,17,ink,2);
        if(old) c.line(x-13,y+13,x+13,y-13,amber,2);
    }
    std::snprintf(b,sizeof b,"%d TRACKS",f.count);
    c.text(20,436,b,16,white);
    std::snprintf(b,sizeof b,"%d STALE",stale);
    c.text(386,436,b,16,stale?amber:dim);
    c.text(500,28,"AIRCRAFT",16,dim);
    c.text(672,28,"NORTH UP",16,dim);
    c.line(500,59,780,59,grid,2);
    if(selected>=0) {
        const auto& a=f.targets[selected];
        c.text(500,78,a.callsign,28,blue);
        c.text(500,141,"ALTITUDE",16,dim); c.text(650,141,"DISTANCE",16,dim);
        std::snprintf(b,sizeof b,"%d ft",a.altitudeFt); c.text(500,166,b,20,white);
        std::snprintf(b,sizeof b,"%.1f NM",a.distanceNm); c.text(650,166,b,20,white);
        c.text(500,222,"TRACK",16,dim); c.text(650,222,"POSITION AGE",16,dim);
        std::snprintf(b,sizeof b,"%03d deg",int(a.heading)); c.text(500,247,b,20,white);
        std::snprintf(b,sizeof b,"%.0f s",a.ageSec); c.text(650,247,b,20,a.ageSec>30 || f.offline?amber:white);
    } else {
        c.text(500,110,"Select an aircraft",20,white);
        c.text(500,160,"Tap a symbol for details.",16,dim);
    }
    c.line(500,296,780,296,grid,2);
    const char* source=ui.mode==FeedMode::Demo?"Simulated traffic":
        ui.mode==FeedMode::Receiver?"Local readsb receiver":"ADSB.lol snapshot";
    c.text(500,311,source,16,ui.mode==FeedMode::Demo || f.offline || f.snapshot?amber:dim);
    if(ui.mode!=FeedMode::Demo && f.snapshotAge>=0) {
        std::snprintf(b,sizeof b,"Last response: %d%s s",f.snapshotAge,f.snapshotAge==301?"+":"");
        c.text(500,334,b,16,dim);
    }
    c.text(500,356,"RANGE",16,dim);
    for(int i=0;i<3;i++) {
        int range=25<<i,x=500+i*96;
        bool active=f.rangeNm==range;
        c.box(x,392,88,54,active?green:grid);
        std::snprintf(b,sizeof b,"%d NM",range);
        c.text(x+13,410,b,16,active?sky:white);
    }
}
}

