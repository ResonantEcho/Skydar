#pragma once
#include "canvas.h"
#if defined(SKYDAR_DEVICE) || !defined(ESP_PLATFORM)
#include "../../device/main/cities.h"
#endif
#include "valley_places.h"
#include "valley_roads.h"
#include "valley_freeways.h"
#include "valley_water.h"
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

namespace valley {
struct Point { int x,y; };
struct Center {
    double lat,lon;
    bool covered() const {
        return lat>=37.52 && lat<=37.95 && lon>=-121.32 && lon<=-120.75;
    }
    // Same north-up azimuthal equidistant projection as skydar::add.
    Point project(double latitude,double longitude,int range) const {
        constexpr double rad=0.017453292519943295;
        double a=lat*rad,b=latitude*rad,d=(longitude-lon)*rad;
        double east=std::cos(b)*std::sin(d);
        double north=std::cos(a)*std::sin(b)-std::sin(a)*std::cos(b)*std::cos(d);
        double dot=std::sin(a)*std::sin(b)+std::cos(a)*std::cos(b)*std::cos(d);
        double span=std::sqrt(east*east+north*north);
        double scale=span>0?210*3440.065*std::atan2(span,dot)/(range*span):0;
        return {240+int(std::lround(east*scale)),240-int(std::lround(north*scale))};
    }
};
inline bool inside(int x,int y,int r) {
    return (x-240)*(x-240)+(y-240)*(y-240)<=r*r;
}
struct Layer {
    static constexpr int side=421;
    uint8_t* mask=nullptr;
    Center origin{};
    int range=0;
    struct Label {int x,y,w; Point p;const char* text;bool focus;};
    Label labels[12]{};
    int count=0;
    void stroke(Point p,Point q,int k) {
        int dx=std::abs(q.x-p.x),dy=-std::abs(q.y-p.y),err=dx+dy;
        while(true) {
            if(inside(p.x,p.y,208)) mask[(p.y-30)*side+p.x-30]=k;
            if(p.x==q.x && p.y==q.y) break;
            int e=2*err;
            if(e>=dy) {err+=dy;p.x+=p.x<q.x?1:-1;}
            if(e<=dx) {err+=dx;p.y+=p.y<q.y?1:-1;}
        }
    }
    template<size_t N> void plot(const int16_t (&data)[N],int k) {
        // Reject distant segments before trigonometry, including when zooming.
        double a=(origin.lat-37.7)*10000,b=(origin.lon+121)*10000;
        for(size_t i=0;i<N;) {
            int n=data[i++];
            int y=data[i],x=data[i+1]; i+=2;
            Point p{};
            bool valid=false;
            for(int j=1;j<n;j++) {
                int v=data[i],u=data[i+1]; i+=2;
                if(std::max(y,v)>=a-range*175 && std::min(y,v)<=a+range*175 &&
                   std::max(x,u)>=b-range*225 && std::min(x,u)<=b+range*225) {
                    if(!valid) p=origin.project(37.7+y*.0001,-121+x*.0001,range);
                    Point q=origin.project(37.7+v*.0001,-121+u*.0001,range);
                    stroke(p,q,k);
                    p=q; valid=true;
                } else valid=false;
                y=v;x=u;
            }
        }
    }
    void place(Point p,const char* name,bool focus) {
        if(count>=12 || !inside(p.x,p.y,194)) return;
        int w=Canvas::width(name,16);
        // Long names can straddle the meridian above their marker.
        for(int option=0;option<3;++option) {
            int x=option==0?p.x+11:option==1?p.x-w-11:p.x-w/2;
            int y=p.y-(option==2?34:10);
            if(!inside(x,y,198) || !inside(x+w,y,198) ||
               !inside(x,y+21,198) || !inside(x+w,y+21,198)) continue;
            bool ok=true;
            for(int i=0;i<count;i++) {
                const auto& l=labels[i];
                if(std::abs(l.y-y)<24 && x<l.x+l.w+20 && x+w+20>l.x) ok=false;
            }
            if(!ok) continue;
            labels[count++]={x,y,w,p,name,focus};
            return;
        }
    }
    bool prepare(Center center,int nm) {
        if(!(std::abs(center.lat)<=90 && std::abs(center.lon)<=180) ||
           (nm!=25 && nm!=50 && nm!=100)) return false;
        if(range==nm && origin.lat==center.lat && origin.lon==center.lon)
            return count || (origin.covered() && mask);
        range=nm;origin=center;count=0;
        if(!origin.covered()) {
#if defined(SKYDAR_DEVICE) || !defined(ESP_PLATFORM)
            // Population order gives major cities priority. Filter by latitude
            // and longitude before projecting, wrapping around the dateline.
            int lat=std::lround(origin.lat*10000),lon=std::lround(origin.lon*10000);
            double bound=std::abs(origin.lat)+nm/59.0;
            int dx=bound>=89 ? 1800000 : int(nm*175/std::cos(bound*0.01745329252));
            for(const auto& city:cities) {
                if(std::abs(city.lat-lat)>nm*175) continue;
                int diff=std::abs(city.lon-lon);
                if(std::min(diff,3600000-diff)>dx) continue;
                place(origin.project(city.lat*.0001,city.lon*.0001,nm),city.name,false);
                if(count==12) break;
            }
#endif
            return count>0;
        }
        if(!mask) {
#ifdef ESP_PLATFORM
            mask=(uint8_t*)heap_caps_malloc(side*side,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
            mask=(uint8_t*)std::malloc(side*side);
#endif
            if(!mask) return false;
        }
        std::memset(mask,0,side*side);
        plot(roads,1);plot(freeways,2);plot(water,3);
        for(const auto& city:places) {
            bool focus=&city==places || &city==places+1;
            if(range<city.minRange || (!focus && city.minRange*2<range)) continue;
            place(origin.project(city.lat,city.lon,range),city.name,focus);
        }
        return true;
    }
    bool terrain(Canvas& c,Center center,int nm) {
        if(!prepare(center,nm)) return false;
        if(origin.covered() && mask) {
            uint16_t colors[]={0,c.ink(0x365568),c.ink(0x546e7b),c.ink(0x287eaf)};
            for(int y=0;y<side;y++) for(int x=0;x<side;x++) {
                int k=mask[y*side+x];
                if(k) c.pixels[(y+30)*800+x+30]=colors[k];
            }
        }
        return true;
    }
    bool paint(Canvas& c,Center center,int nm,int left=0,int right=0,int ySelected=-100,bool labelsOnly=false) {
        if(labelsOnly ? !prepare(center,nm) : !terrain(c,center,nm)) return false;
        for(int i=0;i<count;i++) {
            auto& l=labels[i];
            if(l.x<right && l.x+l.w>left && std::abs(l.y+10-ySelected)<34) continue;
            c.disk(l.p.x,l.p.y,3,l.focus?0xffca72:0x98b6c5);
            c.text(l.x+1,l.y+1,l.text,16,0x071423);
            c.text(l.x,l.y,l.text,16,l.focus?0xffdf9b:0xa4bfcd);
        }
        return true;
    }
};
inline Layer layer;
}
