#include "../hosyond/main/ui.cpp"
#include <cassert>

static uint16_t frame[800*480];
static void draw(unsigned ms) {
    render_frame(frame,ms);
    assert(frame[0]==Canvas::color(0x0d1520));
    if(ui.page!=skydar::Radar)
        assert(frame[460*800+200*int(ui.page)+40]==Canvas::color(0x29d3b8));
}
int main() {
    draw(0);
    assert(ui.radar.f.count>1);
    auto t=ui.radar.f.targets[1];
    release_touch(t.x,t.y,t.x,t.y);
    assert(!std::strcmp(ui.radar.key,t.identity));
    for(int i=0;i<3;i++){
        int x=540+i*96;
        release_touch(x,345,x,345);
        draw(3000+i*1000);
        assert(ui.radar.f.rangeNm==(25<<i));
    }
    release_touch(706,420,706,420);
    draw(6000); assert(ui.page==skydar::Weather);
    release_touch(500,225,120,220);
    draw(7000); assert(ui.page==skydar::Week);
    release_touch(580,180,580,180);
    draw(8000); assert(ui.day==5);
    release_touch(710,450,710,450);
    draw(9000); assert(ui.page==skydar::Air);
    release_touch(75,440,75,440);
    assert(ui.page==skydar::Radar);
    for(unsigned t=0;t<180000;t+=1500) draw(t);
}

