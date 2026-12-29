#pragma once
#include <cmath>
#include <cstdio>

// The gauge allocates one arc to each AQI band. The bands are not equal
// concentration intervals, so interpolate within the selected one.
inline void air(Canvas& c,const skydar::Station& s) {
    constexpr unsigned levels[]={0x46f4b5,0xffdf59,0xff9840,0xff5266,0xbf82ff,0xe94798};
    constexpr const char* names[]={"Good","Moderate","Unhealthy (SG)","Unhealthy","Very unhealthy","Hazardous"};
    constexpr int bounds[]={0,50,100,150,200,300,500};
    constexpr unsigned ink=0xf1f9ff, dim=0xacc7dc;
    const auto& a=s.data;
    const int band=skydar::category(a.aqi);
    char buf[24];
    c.gradient(20,84,348,306,22,0x173254,0x0e213b);
    constexpr int x=194,y=242;
    constexpr float rad=0.01745329252f;
    c.disk(x,y,101,0x1b3a57);
    c.disk(x,y,99,0x102643);
    c.disk(x,y,90,0x0c203b);
    for(int i=0;i<6;i++){
        for(int deg=-130+44*i;deg<=-90+44*i;++deg){
            const float dx=std::sin(deg*rad),dy=-std::cos(deg*rad);
            c.line(x+108*dx,y+108*dy,x+126*dx,y+126*dy,levels[i],3);
        }
    }
    float part=float(a.aqi-bounds[band])/(bounds[band+1]-bounds[band]);
    part=part<0?0:part>1?1:part;
    float angle=(-130+44*band+40*part)*rad;
    int u=x+117*std::sin(angle), v=y-117*std::cos(angle);
    c.disk(u,v,15,0x09172a);
    c.disk(u,v,11,ink);
    c.disk(u,v,6,levels[band]);
    c.center(x,189,"US AQI",16,dim);
    std::snprintf(buf,sizeof buf,"%d",a.aqi);
    c.center(x,215,buf,40,ink);
    c.center(x,265,names[band],band==2||band==4?16:24,levels[band]);
    c.center(98,337,"0",16,dim);
    c.center(288,337,"500",16,dim);

    for(int i=0;i<2;i++){
        int top=84+160*i, cy=top+73;
        unsigned accent=i?0xbbb0ff:0x6bdeff;
        c.gradient(384,top,396,146,22,i?0x302c61:0x0e425c,i?0x1b2047:0x102b47);
        c.text(408,top+19,i?"Ozone":"Fine particles",24,ink);
        c.text(408,top+55,i?"O3":"PM2.5",16,accent);
        std::snprintf(buf,sizeof buf,"%.1f",i?a.ozone:a.pm);
        c.text(408,top+88,buf,24,ink);
        c.text(499,top+94,"ug/m3",16,dim);
        constexpr int cx=694;
        c.disk(cx,cy,56,i?0x393774:0x144f69);
        c.disk(cx,cy,54,i?0x28275a:0x0f3c57);
        if(i){
            for(int dir:{-1,1}){
                c.line(cx,cy-15,cx+dir*29,cy+11,0x8d8af1,8);
                c.disk(cx+dir*29,cy+11,14,0x948aff);
                c.disk(cx+dir*29-4,cy+7,5,0xd1caff);
            }
            c.disk(cx,cy-15,17,accent);
            c.disk(cx-5,cy-20,6,ink);
        } else {
            constexpr int dust[][3]={{-32,-10,6},{-13,-26,8},{10,-34,4},{24,-17,10},
                {36,5,4},{21,19,6},{-1,3,13},{-26,20,10},{-4,33,5},{-8,-13,3}};
            for(const auto& d:dust){
                c.disk(cx+d[0],cy+d[1],d[2],d[2]>=9?accent:0x37a9df);
                if(d[2]>=8)c.disk(cx+d[0]-3,cy+d[1]-3,3,0xe5faff);
            }
        }
    }
}
