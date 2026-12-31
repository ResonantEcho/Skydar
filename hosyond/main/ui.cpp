#include "canvas.h"
#include "station.h"
#include "visuals.h"

static skydar::Station ui;
extern "C" void release_touch(int x,int y,int u,int v) {
    if(std::abs(x-u)>14 || std::abs(y-v)>14 || !sky::radarControls(ui,u,v)) ui.release(x,y,u,v);
    std::printf("SKYDAR page=%d range=%d day=%d aircraft=%s\n",
                int(ui.page),int(ui.radar.f.rangeNm),ui.day+1,ui.radar.key);
}
extern "C" void render_frame(uint16_t *pixels,unsigned ms) {
    Canvas canvas{pixels};
    ui.radar.refresh(ms/1000);
    sky::draw(canvas,ui,sky::sweep(ms));
}

