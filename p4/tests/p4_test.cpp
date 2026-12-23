#ifdef NDEBUG
#undef NDEBUG
#endif
#include "p4_model.h"
#include "hd.h"
#include <string>
#include <cassert>
#include <cstdio>
#include <utility>

struct MockHD {
    int buttons=0, rings=0, highlights=0;
    std::string labels;
    static void check(int x,int y) {
        assert(x>=0 && x<800 && y>=0 && y<480);
    }
    void box(int x,int y,int w,int h,unsigned) {
        assert(w>0 && h>0);
        check(x,y);
        check(x+w-1,y+h-1);
        if (y==392) ++buttons;
    }
    void line(int x,int y,int a,int b,unsigned,int width) {
        assert(width>0);
        check(x,y);
        check(a,b);
    }
    void circle(int x,int y,int r,unsigned,int width) {
        assert(r>0 && width>0);
        check(x-r,y-r);
        check(x+r,y+r);
        if (r>=70) ++rings;
        if (r==17) ++highlights;
    }
    void text(int x,int y,const char* s,int size,unsigned) {
        check(x,y);
        check(x,y+size-1);
        assert(size>0 && s && *s);
        labels+=s;
        labels+='|';
    }
    bool has(const char* s) const { return labels.find(s)!=std::string::npos; }
};

static void sourceRenderingTests() {
    using namespace skydar;
    Instrument ui;
    ui.refresh(0);
    ui.selectMode(FeedMode::Receiver);
    MockHD waiting{};
    paint(waiting,ui,0);
    assert(waiting.has("WAIT") && waiting.has("Local readsb receiver") && !waiting.has("DEMO"));
    LiveBatch batch;
    batch.observe(0,0,0.1,0,90,0,"TEST01",1200,"abc123");
    ui.acceptLive(batch,1);
    MockHD online{};
    paint(online,ui,0);
    assert(online.has("LIVE") && online.has("1 TRACKS") && !online.has("Simulated traffic"));
    ui.failLive(2);
    MockHD failed{};
    paint(failed,ui,0);
    assert(failed.has("OFFLINE") && failed.has("1 STALE"));
    ui.selectMode(FeedMode::PublicSnapshot);
    ui.acceptLive(batch,2);
    MockHD snapshot{};
    paint(snapshot,ui,0);
    assert(snapshot.has("SNAPSHOT") && snapshot.has("ADSB.lol snapshot"));
}

static void instrumentTests() {
    using namespace skydar;
    Instrument ui{};
    ui.refresh(0);
    assert(ui.f.rangeNm==50 && ui.f.count==7);
    for (int x : {480,499,588,595,684,691,780,787,788,799,800})
        ui.tap(x,420);
    for (int y : {-1,391,446,480}) ui.tap(500,y);
    assert(ui.f.rangeNm==50 && !std::strcmp(ui.key,"SIM101"));
    ui.tap(5,5);
    assert(!*ui.key);
    MockHD blank{};
    paint(blank,ui,0);
    assert(blank.highlights==0 && blank.has("Select an aircraft"));
    assert(blank.has("7 TRACKS") && blank.has("1 STALE"));
    const int i=hdSelected(ui.f,"SIM606");
    assert(i>=0);
    const auto& t=ui.f.targets[i];
    ui.tap(t.x,t.y);
    assert(!std::strcmp(ui.key,"SIM606"));
    MockHD selected{};
    paint(selected,ui,90);
    assert(selected.highlights==1 && selected.has("SIM606") && selected.has("33000 ft"));
    ui.tap(500,392);
    assert(ui.f.rangeNm==25 && !*ui.key);
    ui.tap(779,445);
    assert(ui.f.rangeNm==100 && ui.f.count==9);
    ui.tap(596,392);
    assert(ui.f.rangeNm==50);
    ui.refresh(25);
    for (int j=0;j<3;++j) {
        ui.tap(500+96*j,420);
        assert(ui.f.rangeNm==(25<<j) && ui.seconds==25);
        for (int angle : {0,90,180,270,359}) {
            MockHD c{};
            paint(c,ui,angle);
            assert(c.buttons==3 && c.rings==3 && c.has("DEMO"));
            assert(c.has("25 NM") && c.has("50 NM") && c.has("100 NM"));
        }
    }
}

int main() {
    instrumentTests();
    sourceRenderingTests();
    using namespace skydar;

    Frame f{};
    assert(add(f,0,0,0,0,0,0,"SAME",1000,"abc123"));
    assert(hdPick(f,264,240)==0 && hdPick(f,265,240)==-1);
    assert(add(f,0,0,0.2,0,0,0,"SAME",1000,"abc124"));
    std::swap(f.targets[0],f.targets[1]);
    assert(hdSelected(f,"abc123")==1);
    f.targets[0]=f.targets[1];
    assert(hdSelected(f,"abc123")==-1);
    f.targets[0].x=479;
    assert(hdPick(f,480,240)==-1);
    std::puts("P4 landscape tests passed");
}

