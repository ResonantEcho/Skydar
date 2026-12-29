#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <cstring>

// RGB565 software canvas for the RAM demo. Glyphs are five columns, bit 0 at top.
struct Canvas {
    uint16_t *pixels;
    static uint16_t color(unsigned c) {
        return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
    }
    void box(int x,int y,int w,int h,unsigned c) {
        int right=std::min(800,x+w),bottom=std::min(480,y+h);
        x=std::max(x,0);
        if(right<=x) return;
        for(int j=std::max(0,y);j<bottom;j++)
            std::fill_n(pixels+j*800+x,right-x,color(c));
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
    void text(int x,int y,const char* s,int size,unsigned c) {
        static constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.>%/-";
        static constexpr uint8_t glyph[][5]={
            {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
            {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
            {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
            {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
            {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
            {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
            {3,4,120,4,3},{97,81,73,69,67},{62,81,73,69,62},{0,66,127,64,0},
            {98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57},
            {62,73,73,73,48},{1,97,17,9,7},{54,73,73,73,54},{6,73,73,73,62},
            {0,96,96,0,0},{0,65,34,20,8},{99,19,8,100,99},{64,32,8,4,2},{8,8,8,8,8}};
        static_assert(sizeof glyph/5==sizeof alphabet-1);
        int scale=size>=28?4:2, height=size==20?3:scale;
        for(;*s;s++,x+=scale*6) {
            char ch=*s;
            if(ch>='a' && ch<='z') ch-=32;
            auto p=std::strchr(alphabet,ch);
            if(!p) continue;
            for(int i=0;i<5;i++) for(int j=0;j<7;j++)
                if(glyph[p-alphabet][i]&(1<<j)) box(x+i*scale,y+j*height,scale,height,c);
        }
    }
};
