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
}

inline void weather(Canvas& c,const skydar::Station& s,bool metric=false,bool wind=false) {
    using namespace forecast_art;
    const auto& a=s.data;
    char t[52];
    c.gradient(20,80,368,314,22,0x20429a,0x63c9fb);
    if(a.code<=2) sun(c,297,153,36);
    if(a.code!=0) cloud(c,286,177,0xf0f8ff);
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
