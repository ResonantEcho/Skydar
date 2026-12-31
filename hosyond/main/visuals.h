#pragma once
#include "air.h"
#include "valley.h"
#include "weather.h"

namespace sky {
constexpr double miles(double nm) { return nm * (1852.0 / 1609.344); }
constexpr unsigned bg=0x0d1520, aqua=0x29d3b8, ice=0xf2f7ff, blue=0x3b82f6,
    muted=0xaabdd1, violet=0xb39aff, gold=0xf5a623, coral=0xff7c82;
inline void glass(Canvas& c,int x,int y,int w,int h,int r,unsigned border=0x35485e,
                  unsigned top=0x203044,unsigned bottom=0x182330) {
    // Precompose the tint over slate to avoid a framebuffer read or blur.
    c.round(x,y,w,h,r,border);
    c.gradient(x+1,y+1,w-2,h-2,r-1,top,bottom);
}
constexpr float rad=0.01745329252f;

inline void plane(Canvas& c,int x,int y,float heading,unsigned ink) {
    float a=heading*rad,dx=std::sin(a),dy=-std::cos(a);
    auto stroke=[&](int u,int v,int p,int q,int w){
        c.line(x+u*dx-v*dy,y+u*dy+v*dx,x+p*dx-q*dy,y+p*dy+q*dx,ink,w);
    };
    stroke(12,0,-11,0,4);
    stroke(14,0,9,0,2);
    for(int d:{-1,1}) {
        stroke(5,0,-3,12*d,3);
        stroke(1,0,-3,10*d,2);
        stroke(-7,0,-11,5*d,2);
    }
}

constexpr unsigned altitudeColor(int ft) {
    return ft>=30000?violet:ft>=10000?0x61b5ff:aqua;
}
constexpr unsigned targetColor(int ft,bool selected,bool stale) {
    return stale?coral:selected?gold:altitudeColor(ft);
}
inline void militaryMark(Canvas& c,int x,int y) {
    for(int dx:{-1,1}) for(int dy:{-1,1}) {
        c.line(x+dx*19,y+dy*19,x+dx*12,y+dy*19,gold,2);
        c.line(x+dx*19,y+dy*19,x+dx*19,y+dy*12,gold,2);
    }
}
inline void brand(Canvas& c,int x,int y) {
    c.circle(x,y,15,aqua,2);
    c.circle(x,y,8,0x239899,2);
    c.line(x,y,x+12,y-13,aqua,2);
    c.disk(x,y,3,ice);
    c.text(x+24,y-13,"SKY",24,0x64baff);
    c.text(x+24+Canvas::width("SKY",24),y-13,"DAR",24,aqua);
}

constexpr int rangeY=322, weatherY=387, navH=60;
constexpr int mapX=12, mapY=422, mapW=102, mapH=45;
constexpr int trafficX=499, weatherX=645, navW=137;
inline float sweep(unsigned ms) {return float(ms%10000)*0.036f;}
// Both S3 variants share these hit boxes. The P4 demo has its own layout.
inline void mapControl(Canvas& c,int x,int y,int w,int h) {
    glass(c,x,y,w,h,12,0x44648a,0x203854,0x142337);
}
inline void destination(Canvas& c,int x) {
    glass(c,x,weatherY,navW,navH,12,0x3867a4,0x203e64,0x182e4c);
}
inline bool radarControls(skydar::Station& ui,int u,int v) {
    if(ui.page!=skydar::Radar || u<480 || v<290) return false;
    if(u>=weatherX && u<weatherX+navW && v>=weatherY && v<weatherY+navH) ui.page=skydar::Weather;
    else if(v>=rangeY && v<rangeY+54) ui.radar.tap(u,392);
    return true;
}

inline void ageBadge(Canvas& c,const skydar::Frame& f) {
    char t[40];
    if(f.snapshotAge>=0) std::snprintf(t,sizeof t,"%d s ago",f.snapshotAge);
    else std::snprintf(t,sizeof t,"No data");
    glass(c,366,14,100,27,10);
    c.center(416,19,t,16,f.snapshotAge<0 || f.snapshotAge>180?gold:aqua);
}

inline void positionAge(Canvas& c,const skydar::Frame& f,int selected) {
    if(selected<0) return;
    char t[40];
    const auto& p=f.targets[selected];
    c.box(500,265,280,22,0x152435);
    std::snprintf(t,sizeof t,"Position age  %.0f s",p.ageSec);
    c.center(640,267,t,16,p.ageSec>180?coral:muted);
}

inline void radar(Canvas& c,const skydar::Instrument& ui,float angle,int temp,bool metric,const char* status=nullptr,const char* model=nullptr,bool personal=false,const valley::Center* map=nullptr,Overlay* overlay=nullptr,bool partial=false,bool cards=false) {
    auto& f=ui.f;
    int selected=skydar::hdSelected(f,ui.key);
    char t[40];
    if(!partial) {
        c.box(0,0,800,480,bg);
        glass(c,2,2,476,476,18,0x255064,0x112537,0x0e1b2a);
        c.disk(240,240,216,0x133346);
        c.circle(240,240,216,0x1f425e,1);
        // Paint each annulus once, keeping PSRAM bandwidth available for LCD scanout.
        for(int y=-210;y<=210;y++) {
            int last=-1;
            for(int r=((std::abs(y)+6)/7)*7;r<=210;r+=7) {
                int edge=int(std::sqrt(float(r*r-y*y)));
                unsigned ink=Canvas::mix(0x104151,0x0d2030,r,210);
                c.box(240+last+1,240+y,edge-last,1,ink);
                c.box(240-edge,240+y,edge-last,1,ink);
                last=edge;
            }
        }
        if(angle>=0) {
        // Fading sweep sector, drawn beneath the reticle and target symbols.
        for(int i=0;i<=160;i++){
            float a=(angle-40+i*0.25f)*rad;
            c.line(240,240,240+209*std::sin(a),240-209*std::cos(a),
                   Canvas::mix(0x102b3b,0x158478,i,160),2);
        }
        }
        for(int r:{70,140,210}) c.circle(240,240,r,r==210?0x45969e:0x285968,1);
        for(int n=0;n<360;n+=5) {
            float dx=std::sin(n*rad),dy=-std::cos(n*rad);
            if(n%45==0) for(int j=10;j<202;j+=8)
                c.line(240+j*dx,240+j*dy,240+(j+3)*dx,240+(j+3)*dy,0x326372,1);
            int v=n%30?205:199;
            c.line(240+v*dx,240+v*dy,240+210*dx,240+210*dy,n%30?0x368698:0x82dded,2);
        }
        if(map) valley::layer.terrain(c,*map,f.rangeNm);
        glass(c,483,2,315,476,16,0x384e63,0x19283b,0x111d2c);
        c.text(503,16,"AIRCRAFT",16,0x83c9ff);
        // Paired destinations share a baseline and the same icon/label rhythm.
        if(f.snapshot) {
            destination(c,trafficX);
            for(int row=0;row<3;row++) {
                int y=weatherY+21+row*9;
                c.disk(trafficX+14,y,2,0x94cfff);
                c.round(trafficX+20,y-1,16,3,1,0x94cfff);
            }
            c.text(trafficX+46,weatherY+9,"Traffic",18,ice);
        }
        destination(c,weatherX);
        forecast_art::sun(c,weatherX+23,weatherY+30,9);
        c.text(weatherX+44,weatherY+9,"Weather",18,ice);
        std::snprintf(t,sizeof t,"%d %c",temp,metric?'C':'F');
        c.text(weatherX+44,weatherY+32,temp==-999?"Forecast":t,16,0x94cfff);
        c.text(501,297,"RADAR RANGE",16,muted);
        for(int i=0;i<3;i++) {
            int x=500+96*i,range=25<<i;
            bool active=range==f.rangeNm;
            glass(c,x,rangeY,88,54,11,active?aqua:0x35485e,active?0x195354:0x203044,active?0x143b40:0x182330);
            std::snprintf(t,sizeof t,"%.1f mi",miles(range));
            c.center(x+44,rangeY+18,t,16,active?aqua:ice);
        }
        if(f.snapshot) c.center(640,451,personal?"Personal":"ADSB.lol / ODbL",16,muted);
    }
    if((selected>=0 || f.snapshot) && !cards) {
        glass(c,498,44,285,51,12,0x396384,0x213d59,0x162c42);
        const char* labels[]={"Altitude",f.snapshot?"Ground speed":"Position age","Distance","Track"};
        for(int i=0;i<4;i++) {
            int x=498+i%2*146,y=100+i/2*81;
            constexpr unsigned accents[]={0xd5baff,0x59e6c4,0x73baff,0xffbf6d};
            constexpr unsigned tops[]={0x432d67,0x123f43,0x193b60,0x443229};
            glass(c,x,y,139,75,11,Canvas::mix(tops[i],accents[i],1,4),tops[i],0x152435);
            c.text(x+11,y+10,labels[i],16,accents[i]);
        }
    }
    c.overlay=overlay;
    if(map && selected>=0) {
        const auto& p=f.targets[selected];
        int span=Canvas::width(p.callsign,16)+40;
        valley::layer.paint(c,*map,f.rangeNm,p.x-(p.x>=240?span:24),p.x+(p.x>=240?24:span),p.y,true);
    } else if(map) valley::layer.paint(c,*map,f.rangeNm,0,0,-100,true);
    if(angle>=0) c.line(240,240,240+208*std::sin(angle*rad),240-208*std::cos(angle*rad),0x67ffe2,2);
    c.disk(240,240,9,0x19887c); c.disk(240,240,5,ice);
    c.center(240,4,"N",16,aqua); c.center(240,457,"S",16,muted);
    c.center(13,231,"W",16,muted); c.center(467,231,"E",16,muted);
    int stale=0;
    for(int j=0;j<=f.count;j++) {
        int i=j==f.count?selected:j;
        if(i<0 || (j<f.count && i==selected)) continue;
        const auto& p=f.targets[i];
        bool old=p.ageSec>(f.snapshot?180:30);
        stale+=old;
        unsigned col=targetColor(p.altitudeFt,i==selected,old);
        int x=p.x,y=p.y;
        float dx=std::sin(p.heading*rad),dy=-std::cos(p.heading*rad);
        for(int k=0;k<5;k++) {
            int d=18+6*k;
            c.disk(x-d*dx,y-d*dy,k<2?2:1,Canvas::mix(col,0x102939,k+1,6));
        }
        if(i==selected) {
            c.circle(x,y,23,0x855c26,3); c.disk(x,y,21,0x42362a); c.circle(x,y,21,gold,2);
            int w=Canvas::width(p.callsign,16)+14;
            int tx=x>=240?x-w-26:x+26;
            c.round(tx,y-13,w,26,7,gold); c.center(tx+w/2,y-9,p.callsign,16,bg);
        }
        if(p.military) militaryMark(c,x,y);
        plane(c,x,y,p.heading,col);
        if(old) c.line(x-12,y+12,x+12,y-12,coral,2);
    }
    brand(c,30,28);
    if(f.snapshot) {
        ageBadge(c,f);
    } else {
        c.round(398,14,68,27,13,0x3e3026); c.center(432,19,"DEMO",16,gold);
    }
    if(stale) {
        std::snprintf(t,sizeof t,"%d stale",stale);
        c.text(403,398,t,16,coral);
    }
    if(f.snapshot) {
        mapControl(c,364,422,104,45);
        for(int i=0;i<3;i++) c.disk(380,436+i*8,3,altitudeColor(i*15000));
        c.center(423,435,"Legend",16,ice);
    }

    if(selected>=0 && f.targets[selected].military) {
        c.round(598,11,55,27,8,0x543b20);
        c.center(625,15,"MIL",16,0xffc564);
    }
    if(!f.snapshot) c.text(698,16,"DEMO",16,ice);
    if(selected>=0) {
        const auto& p=f.targets[selected];
        c.text(507,47,model?model:(*p.typeCode?p.typeCode:"Model unavailable"),16,ice);
        c.text(507,65,p.callsign,Canvas::width(p.callsign,24)>159?18:24,gold);
        if(f.snapshot) {
            c.text(677,65,"More Info",16,0x79e8db);
            c.line(762,68,768,74,aqua,2); c.line(768,74,762,80,aqua,2);
        }

        const char* compass[]={"N","NE","E","SE","S","SW","W","NW"};
        for(int i=0;i<4;i++) {
            int x=498+i%2*146,y=100+i/2*81;
            if(i==0) {
                if(p.altitudeFt>=1000) std::snprintf(t,sizeof t,"%d,%03d ft",p.altitudeFt/1000,p.altitudeFt%1000);
                else std::snprintf(t,sizeof t,"%d ft",p.altitudeFt);
            } else if(i==1) {
                if(!f.snapshot) std::snprintf(t,sizeof t,"%.0f s",p.ageSec);
                else if(p.groundSpeedMph<0) std::snprintf(t,sizeof t,"N/A");
                else std::snprintf(t,sizeof t,"%d mph",p.groundSpeedMph);
            } else if(i==2) std::snprintf(t,sizeof t,"%.1f mi",miles(p.distanceNm));
            else {
                int hdg=int(p.heading)%360;
                std::snprintf(t,sizeof t,"%03d  %s",hdg,compass[int((p.heading+22.5)/45)&7]);
                c.circle(x+56,y+40,3,ice,2);
            }
            c.text(x+11,y+35,t,Canvas::width(t,21)>121?17:21,ice);
        }
        if(f.snapshot) {
            positionAge(c,f,selected);
        }
    } else if(f.snapshot) {
        const char* prompt=status?status:"Tap an aircraft";
        c.center(640,58,prompt,Canvas::width(prompt,21)>270?16:21,ice);
        for(int i=0;i<4;i++) c.box(510+i%2*146,148+i/2*81,18,2,muted);
    } else {
        c.disk(640,135,44,0x203c5f); plane(c,640,135,35,aqua);
        c.center(640,198,status?status:"Select an aircraft",status && Canvas::width(status,24)>288?18:24,ice);
        if(!status) c.center(640,235,"Tap a plane for flight details",16,muted);
    }
    if(f.snapshot) {
        std::snprintf(t,sizeof t,"%d %s",f.count,f.count==1?"track":"tracks");
        c.text(trafficX+46,weatherY+32,t,16,0x94cfff);
    }
}

inline void draw(Canvas& c,const skydar::Station& s,float angle,bool metric=false,bool wind=false,const char* status=nullptr,unsigned ms=0,const char* model=nullptr,bool personal=false,const valley::Center* map=nullptr) {
    if(s.page==skydar::Radar) {radar(c,s.radar,angle,s.online && !s.data.weatherTime?-999:s.data.temp,metric,status,model,personal,map); return;}
    c.box(0,0,800,480,bg);
    brand(c,37,38);
    const char* tabs[]={"Radar","Weather","7 days","Air quality"};
    c.box(179,26,2,24,0x345575);
    c.text(204,25,tabs[s.page],24,ice);
    if(!s.online) {
        c.round(618,22,162,32,15,0x3e3026);
        c.center(699,29,"SIMULATED DATA",16,gold);
    }
    if(status) c.center(400,212,status,24,gold);
    else if(s.page==skydar::Weather) weather(c,s,metric,wind,ms);
    else if(s.page==skydar::Week) week(c,s,metric);
    else if(s.page==skydar::Air) air(c,s);
    for(int i=0;i<4;i++) {
        int x=i*200;
        bool on=i==s.page;
        c.round(x+10,412,180,55,17,on?aqua:0x152942);
        c.center(x+100,426,tabs[i],24,on?bg:muted);
    }
}
}

