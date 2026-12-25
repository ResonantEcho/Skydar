#include "station.h"

struct Preview {
    void box(int x,int y,int w,int h,unsigned color) {
        printf("<rect x='%d' y='%d' width='%d' height='%d' fill='#%06x'/>\n",x,y,w,h,color);
    }
    void line(int x,int y,int u,int v,unsigned color,int w) {
        printf("<path d='M%d %dL%d %d' stroke='#%06x' stroke-width='%d'/>\n",x,y,u,v,color,w);
    }
    void circle(int x,int y,int r,unsigned color,int w) {
        printf("<circle cx='%d' cy='%d' r='%d' fill='none' stroke='#%06x' stroke-width='%d'/>\n",x,y,r,color,w);
    }
    void text(int x,int y,const char* s,int size,unsigned color) {
        printf("<text x='%d' y='%d' font-size='%d' fill='#%06x'>",x,y+size,size,color);
        for(;*s;s++) {
            if(*s=='<') printf("&lt;");
            else if(*s=='>') printf("&gt;");
            else if(*s=='&') printf("&amp;");
            else putchar(*s);
        }
        puts("</text>");
    }
};

int main(int argc, char** argv) {
    skydar::Station ui;
    if(argc==2) { int page=std::atoi(argv[1]); if(page<0 || page>=skydar::Pages) return 1; ui.page=skydar::Page(page); }
    ui.radar.refresh(0);
    Preview svg;
    puts("<svg xmlns='http://www.w3.org/2000/svg' width='800' height='480' viewBox='0 0 800 480'>"
         "<title>Skydar P4 simulated station</title>"
         "<g font-family='Helvetica,Arial,sans-serif' font-weight='bold' stroke-linecap='round'>");
    skydar::render(svg,ui,58);
    puts("</g></svg>");
}
