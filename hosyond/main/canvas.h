#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include <cmath>
#include "font.h"
// RGB565 software canvas for the RAM demo.
// Snapshot only the first write to each 16 x 8 tile during a radar overlay.
// Storage belongs to the destination buffer and is reused without allocation.
struct Overlay {
    static constexpr int capacity=1536;
    uint16_t* saved=nullptr;
    // A positive slot is currently covered, a negative slot holds clean
    // background from an earlier frame. Zero means no saved copy.
    static constexpr int tileCount=50*60;
    int16_t slots[tileCount]{};
    int count=0,allocated=0,victim=0,copies=0;
    bool valid=false;
    void capture(uint16_t* pixels,int x,int y,int w,int h) {
        if(!valid || x>=800 || y>=480 || x+w<=0 || y+h<=0) return;
        int bottom=std::min(480,y+h),right=std::min(800,x+w);
        for(int v=std::max(0,y)/8;v*8<bottom;v++)
            for(int u=std::max(0,x)/16;u*16<right;u++) {
                int i=v*50+u;
                if(slots[i]>0) continue;
                if(count==capacity) { valid=false; return; }
                ++count;
                if(slots[i]<0) {
                    slots[i]=-slots[i];
                    continue;
                }
                if(allocated<capacity) slots[i]=++allocated;
                else {
                    // count was below capacity. At least one clean slot
                    // exists and can be recycled without losing an undo.
                    while(slots[victim]>=0) victim=(victim+1)%tileCount;
                    slots[i]=-slots[victim];
                    slots[victim]=0;
                    victim=(victim+1)%tileCount;
                }
                ++copies;
                auto src=pixels+v*8*800+u*16;
                auto dst=saved+128*(slots[i]-1);
                for(int j=0;j<8;j++) std::memcpy(dst+j*16,src+j*800,32);
            }
    }
    void reset() {
        std::memset(slots,0,sizeof slots);
        allocated=victim=copies=0;
        count=0;
        valid=saved!=nullptr;
    }
    void restore(uint16_t* pixels) {
        for(int i=0;i<tileCount;i++) {
            if(slots[i]<=0) continue;
            int k=slots[i]-1;
            slots[i]=-slots[i];
            auto dst=pixels+(i/50)*8*800+(i%50)*16;
            auto src=saved+128*k;
            for(int j=0;j<8;j++) std::memcpy(dst+j*800,src+j*16,32);
        }
        count=copies=0;
    }
};

struct Canvas {
    uint16_t *pixels;
    static uint16_t color(unsigned c) {
        return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
    }
    bool night=false;
    Overlay* overlay=nullptr;
    uint16_t ink(unsigned c) const {
        if(!night) return color(c);
        // Warm each drawing primitive before RGB565 packing, without a frame pass.
        unsigned r=(c>>16)&255, g=(c>>8)&255, b=c&255;
        return color(((r+(255-r)*g/510)<<16) | ((g*3/4)<<8) | (b/3));
    }
    void box(int x,int y,int w,int h,unsigned c) {
        if(overlay) overlay->capture(pixels,x,y,w,h);
        int right=std::min(800,x+w),bottom=std::min(480,y+h);
        x=std::max(x,0);
        if(right<=x) return;
        for(int j=std::max(0,y);j<bottom;j++)
            std::fill_n(pixels+j*800+x,right-x,ink(c));
    }
    void line(int x,int y,int u,int v,unsigned c,int width) {
        int dx=std::abs(u-x),dy=-std::abs(v-y),err=dx+dy;
        for(;;) {
            box(x-width/2,y-width/2,width,width,c);
            if(x==u && y==v) break;
            int e=2*err;
            if(e>=dy) {err+=dy; x+=x<u?1:-1;}
            if(e<=dx) {err+=dx; y+=y<v?1:-1;}
        }
    }
    void circle(int x,int y,int r,unsigned c,int width) {
        int a=r,b=0,d=1-r;
        while(a>=b) {
            for(int s:{-1,1}) for(int t:{-1,1}) {
                box(x+s*a-width/2,y+t*b-width/2,width,width,c);
                box(x+s*b-width/2,y+t*a-width/2,width,width,c);
            }
            ++b;
            if(d<0) d+=2*b+1;
            else { --a; d+=2*(b-a)+1; }
        }
    }
    static unsigned mix(unsigned a,unsigned b,int n,int d) {
        unsigned out=0;
        for(int shift:{0,8,16})
            out|=((((a>>shift)&255)*(d-n)+((b>>shift)&255)*n)/d)<<shift;
        return out;
    }
    void disk(int x,int y,int r,unsigned c) {
        for(int j=-r;j<=r;j++) {
            int d=int(std::sqrt(float(r*r-j*j)));
            box(x-d,y+j,d*2+1,1,c);
        }
    }
    void gradient(int x,int y,int w,int h,int r,unsigned a,unsigned b) {
        r=std::min(r,std::min(w,h)/2);
        for(int j=0;j<h;j++) {
            int v=std::max(0,r-1-std::min(j,h-1-j));
            int inset=v?r-int(std::sqrt(float(r*r-v*v))):0;
            box(x+inset,y+j,w-2*inset,1,mix(a,b,j,h));
        }
    }
    void round(int x,int y,int w,int h,int r,unsigned c) {gradient(x,y,w,h,r,c,c);}
    static const panel_font::Glyph& glyph(char ch,int size) {
        auto table=size>=40?panel_font::g40:size>=24?panel_font::g24:
                   size==21?panel_font::g21:size==18?panel_font::g18:
                   size==17?panel_font::g17:panel_font::g16;
        return table[(ch>=32 && ch<=126)?ch-32:0];
    }
    static int width(const char* s,int size) {
        int w=0;
        for(;*s;++s) w+=glyph(*s,size).advance;
        return w;
    }
    void text(int x,int y,const char* s,int size,unsigned c) {
        uint16_t fg=ink(c);
        for(;*s;s++) {
            auto g=glyph(*s,size);
            if(overlay) overlay->capture(pixels,x+g.x,y+g.y,g.w,g.h);
            for(int j=0,k=0;j<g.h;j++) for(int i=0;i<g.w;i++,k++) {
                unsigned u=x+g.x+i,v=y+g.y+j;
                int a=(panel_font::bits[g.off+k/4]>>(2*(k%4)))&3;
                if(u>=800 || v>=480 || !a) continue;
                auto& bg=pixels[v*800+u];
                if(a==3) {bg=fg; continue;}
                unsigned rb=((fg&0xf81f)*a+(bg&0xf81f)*(3-a));
                unsigned green=((fg&0x7e0)*a+(bg&0x7e0)*(3-a));
                bg=(((rb&0x3f800)/3)&0xf800)|((green/3)&0x7e0)|((rb&127)/3);
            }
            x+=g.advance;
        }
    }
    void center(int x,int y,const char* s,int size,unsigned c) {
        text(x-width(s,size)/2,y,s,size,c);
    }
};

