#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace forecast_art {
inline void sun(Canvas& c,int x,int y,int r) {
    for(int k=0;k<12;k++){
        float a=k*0.52359878f;
        auto dx=std::cos(a),dy=std::sin(a);
        c.line(x+int(dx*(r+5)),y+int(dy*(r+5)),x+int(dx*(r+r/2+2)),y+int(dy*(r+r/2+2)),0xffe799,r>20?4:2);
    }
    c.disk(x,y,r,0xffa43b);
    c.disk(x,y-r/8,r-r/9,0xffd550);
    c.disk(x,y-r/5,r*2/3,0xffe774);
}
inline void cloud(Canvas& c,int x,int y,unsigned color) {
    c.disk(x-16,y,10,color);
    c.disk(x+16,y,10,color);
    c.disk(x-3,y-8,16,color);
    c.round(x-17,y-6,34,17,4,color);
}
inline void drop(Canvas& c,int x,int y,int r,unsigned color) {
    c.disk(x,y,r,color);
    for(int j=0;j<r*2;j++) c.box(x-j/2,y-2*r+j,j/2*2+1,1,color);
}
inline void symbol(Canvas& c,int x,int y,int i,unsigned col) {
    if(i==0) drop(c,x,y+3,10,col);
    if(i==1) {
        for(int j=-1;j<=1;j++){
            int u=x+(j==0?14:6),v=y+j*9;
            c.round(x-15,v,u-x+16,3,1,col);
            c.disk(u,v-2,4,col);
            c.disk(u,v-2,2,0x13263e);
        }
    }
    if(i==2) {
        c.disk(x,y,15,col); c.disk(x,y,12,0x13263e);
        c.line(x,y,x+7,y-7,col,3); c.disk(x,y,3,col);
    }
    if(i==3) {
        c.disk(x-9,y-2,6,col); c.disk(x,y-6,8,col); c.disk(x+9,y-2,6,col);
        c.box(x-9,y-3,18,8,col);
        for(int j=-1;j<=1;j++) c.line(x+7*j,y+8,x+7*j-2,y+13,col,2);
    }
}
// Stateless motion on the existing RGB565 canvas. All scene coordinates
// stay inside the landscape, clear of the temperature and condition text.
struct Scene {
    int code;
    bool night;
    unsigned ms;
    bool fog() const { return code==45 || code==48; }
    bool snow() const { return (code>=71 && code<=77) || code==85 || code==86; }
    bool storm() const { return code==95 || code==96 || code==99; }
    bool drizzle() const { return code>=51 && code<=57; }
    bool rain() const { return drizzle() || (code>=61 && code<=67) || (code>=80 && code<=82) || storm(); }
    int wave(unsigned period,int amplitude,int offset=0) const {
        return int(amplitude*std::sin(6.2831853f*((ms+offset)%period)/period));
    }
    void sky(Canvas& c) const {
        bool grey=code>=3;
        unsigned top=night?0x08142e:storm()?0x282452:grey?0x284466:0x173f99;
        unsigned bottom=night?0x3b5383:storm()?0x746194:grey?0x80acc6:0x6acbff;
        c.gradient(20,80,368,314,22,top,bottom);
        if(code>=0 && code<=2) {
            if(night) {
                for(int i=0;i<17;i++)
                    c.disk(193+i*71%180,94+i*37%85,1,
                           Canvas::mix(0x627cb5,0xffffff,10+wave(4300,10,i*720),20));
                c.disk(299,148,32,0xfff4ce);
                c.disk(312,137,29,0x17294d);
            } else {
                int r=30+wave(5500,2);
                for(int i=0;i<12;i++){
                    float a=i*0.5235988f+(ms%6000)*0.5235988f/6000;
                    int x=int(38*std::cos(a)),y=int(38*std::sin(a));
                    c.line(299+x,148+y,299+x*4/3,148+y*4/3,0xffe288,4);
                }
                c.disk(299,148,r,0xffac40);
                c.disk(299,145,r-3,0xffdb57);
                c.disk(299,140,r-11,0xffea91);
            }
        }
        if(code==0 || code>99) return;
        int dx=wave(14000,16);
        if(code>1) cloud(c,328-dx,140,night?0x455980:0xb3c9df);
        if(code==1) {cloud(c,275+dx,178,night?0x8496bc:0xfffafa);return;}
        unsigned light=storm()?0x8996bf:night?0x818fb2:0xe3f2ff;
        unsigned dark=storm()?0x525c8c:night?0x536894:0xb1cde5;
        int x=282+dx,y=code==2?178:158;
        c.disk(x-35,y,18,dark);
        c.disk(x+32,y-3,21,dark);
        c.disk(x-6,y-17,30,dark);
        c.round(x-36,y-9,70,28,11,dark);
        c.disk(x-32,y-5,17,light);
        c.disk(x+24,y-8,20,light);
        c.disk(x-7,y-20,27,light);
        c.round(x-32,y-12,61,24,10,light);
    }
    void foreground(Canvas& c) const {
        if(fog()) {
            for(int i=0;i<8;i++) {
                int x=235+wave(8100+i*430,32,i*1400), y=184+14*i;
                int w=81+(i*29)%38;
                if(i>=4){x=105+wave(10300,55,i*2700);w+=100;}
                c.round(x,y,w,6,3,night?0x92a7c6:0xd1e4ef);
            }
        }
        if(snow() || rain()) {
            bool heavy=code==65 || code==75 || code==82 || code==86 || storm();
            int count=heavy?38:drizzle()?13:24;
            for(int i=0;i<count;i++) {
                unsigned period=(snow()?4200:drizzle()?2300:1200)+(i%5)*143;
                int y=178+int(((ms+317u*i)%period)*109/period);
                int x=233+(i*67)%130;
                unsigned tint=i%3?0xc6efff:0x7bbde7;
                if(snow()) {
                    x+=wave(3200,8,i*381);
                    c.disk(x,y,i%3?2:3,0xf1fcff);
                    if(i%4==0) {c.box(x-4,y,9,1,0xffffff);c.box(x,y-4,1,9,0xffffff);}
                } else if((code==96 || code==99) && i%3==0) c.disk(x,y,3,0xe8f2ff);
                else {
                    x-=(y-178)/6;
                    c.line(x,y,x-2,y+(drizzle()?4:heavy?11:8),tint,drizzle()?1:2);
                }
            }
        }
        // A single localized bolt every seven seconds. Never flash the panel.
        unsigned phase=ms%7000;
        if(storm() && phase<850) {
            int x=282+wave(14000,16);
            unsigned bolt=Canvas::mix(0xffec85,0x9590af,phase,850);
            c.line(x+6,174,x-13,203,bolt,6);
            c.line(x-13,203,x+8,201,bolt,5);
            c.line(x+8,201,x-10,235,bolt,4);
        }
    }
};
}

inline void weather(Canvas& c,const skydar::Station& s,bool metric=false,bool wind=false,unsigned ms=0) {
    using namespace forecast_art;
    const auto& a=s.data;
    char t[52];
    Scene scene{a.code,a.nightSky,ms};
    scene.sky(c);
    // Three ridgelines, clipped above the footer of the illustrated panel.
    static constexpr int peaks[][12]={
        {274,256,269,244,252,238,215,238,222,250,224,202},
        {260,273,256,270,279,260,269,247,258,237,251,236},
        {280,275,287,296,297,302,294,291,277,280,265,257}};
    constexpr unsigned mountains[]={0x4873ca,0x3054aa,0x162e70};
    for(int i=0;i<3;i++) for(int j=0;j<368;j++){
        int k=j/34,top=peaks[i][k]+(peaks[i][k+1]-peaks[i][k])*(j%34)/34;
        c.box(20+j,top,1,320-top,mountains[i]);
    }
    scene.foreground(c);
    c.gradient(20,299,368,95,22,0x162e70,0x101f49);
    c.text(46,105,"CURRENT",16,0xc1eaff);
    std::snprintf(t,sizeof t,"%d %c",a.temp,metric?'C':'F');
    c.text(44,132,t,40,0xffffff);
    c.text(45,183,skydar::condition(a.code),24,0xffffff);
    std::snprintf(t,sizeof t,"Feels like %d %c",a.feels,metric?'C':'F');
    c.text(46,217,t,16,0xffffff);
    c.box(204,330,1,42,0x45649b);
    for(int i=0;i<2;i++){
        c.center(110+i*186,322,i?"LOW":"HIGH",16,i?0x7bdeff:0xffd781);
        std::snprintf(t,sizeof t,"%d %c",i?a.days[0].low:a.days[0].high,metric?'C':'F');
        c.center(110+i*186,346,t,24,0xffffff);
    }
    const char* labels[]={"Humidity","Wind","Pressure","Rain chance"};
    const char* formats[]={"%d%%",wind?"%d km/h":"%d mph","%d hPa","%d%%"};
    const int values[]={a.humidity,a.wind,a.pressure,a.days[0].rain};
    constexpr unsigned accents[]={0x4dddfa,0x46f4cf,0xb19cff,0x70aaff};
    for(int i=0;i<4;i++){
        int y=81+81*i;
        c.round(404,y,376,69,16,0x13263e);
        symbol(c,443,y+34,i,accents[i]);
        c.text(477,y+25,labels[i],16,0xcedef7);
        std::snprintf(t,sizeof t,formats[i],values[i]);
        c.center(693,y+21,t,24,accents[i]);
    }
}

inline void week(Canvas& c,const skydar::Station& s,bool metric=false) {
    using namespace forecast_art;
    char t[96];
    const auto& a=s.data;
    int lo=a.days[0].low,hi=a.days[0].high;
    for(const auto& d:a.days){lo=std::min(lo,d.low);hi=std::max(hi,d.high);}
    for(int i=0;i<7;i++){
        const auto& d=a.days[i];
        int x=70+110*i;
        bool selected=i==s.day;
        if(selected) c.round(x-52,82,104,253,18,0x46f4cf);
        c.gradient(x-50,84,100,249,16,selected?0x195065:0x192e4d,selected?0x123445:0x0e2037);
        c.center(x,99,d.name,24,selected?0x62ffe3:0xf2f6ff);
        std::snprintf(t,sizeof t,"%d",d.high);
        c.center(x,140,t,24,0xffc475);
        auto y=[&](int v){return 243-(v-lo)*66/(hi-lo+1);};
        c.round(x-6,174,12,73,6,0x071325);
        c.gradient(x-6,y(d.high),12,y(d.low)-y(d.high)+3,5,0xffac62,0x58cbff);
        std::snprintf(t,sizeof t,"%d",d.low);
        c.center(x,254,t,24,0x76ccff);
        drop(c,x-20,304,5,0x62dafa);
        std::snprintf(t,sizeof t,"%d%%",d.rain);
        c.center(x+9,294,t,16,0xe7f4ff);
    }
    const auto& d=a.days[s.day];
    std::snprintf(t,sizeof t,"%s     High %d %c     Low %d %c     Rain %d%%",d.name,d.high,metric?'C':'F',d.low,metric?'C':'F',d.rain);
    c.center(400,353,t,24,0xdbefff);
}

