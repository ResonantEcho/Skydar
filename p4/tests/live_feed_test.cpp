#ifdef NDEBUG
#undef NDEBUG
#endif
#include "hd.h"
#include <cassert>
#include <cstring>
#include <cstdio>

int main() {
    using namespace skydar;
    Instrument ui;
    ui.refresh(0);
    assert(ui.f.demo && ui.f.count>0);
    ui.selectMode(FeedMode::Receiver);
    assert(!ui.f.demo && ui.f.offline && ui.f.count==0 && !*ui.key);
    ui.refresh(10);
    assert(ui.f.count==0);
    LiveBatch batch;
    batch.observe(0,0,0.1,0,90,5,"TEST01",1200,"abc123");
    batch.observe(0,0,0.7,0,90,0,"TEST02",2000,"abc124");
    batch.observe(0,0,1.3,0,90,295,"TEST03",3000,"abc125");
    ui.acceptLive(batch,10);
    assert(!ui.f.offline && ui.f.count==2 && ui.f.targets[0].ageSec==5);
    ui.tap(ui.f.targets[0].x,ui.f.targets[0].y);
    assert(!std::strcmp(ui.key,"abc123"));
    ui.tap(500,410);
    assert(ui.f.rangeNm==25 && ui.f.count==1 && !std::strcmp(ui.key,"abc123"));
    ui.tap(692,410);
    assert(ui.f.rangeNm==100 && ui.f.count==3);
    ui.refresh(16);
    assert(ui.f.count==2 && ui.f.targets[0].ageSec==11);
    ui.failLive(20);
    assert(ui.f.offline && ui.f.count==2 && !ui.f.demo);
    ui.refresh(306);
    assert(ui.f.count==1 && !*ui.key);
    ui.refresh(311);
    assert(ui.f.count==0 && !ui.f.demo);
    ui.acceptLive(LiveBatch{},312);
    assert(!ui.f.offline && ui.f.count==0);
    ui.refresh(343);
    assert(ui.f.offline);
    ui.selectMode(FeedMode::PublicSnapshot);
    assert(ui.f.offline && ui.f.snapshot && ui.f.count==0);
    ui.acceptLive(batch,350);
    ui.refresh(530);
    assert(!ui.f.offline && ui.f.snapshot && ui.f.snapshotAge==180 && ui.f.count==2);
    ui.selectMode(FeedMode::Demo);
    assert(ui.f.demo && !ui.f.offline && ui.f.count>0);
    ui.failLive(531);
    assert(ui.f.demo);
    LiveFeed feed;
    feed.accept(batch,UINT32_MAX-3);
    auto wrapped=feed.frame(1,1,FeedMode::Receiver);
    assert(wrapped.targets[0].ageSec==10 && !wrapped.offline);
    std::puts("Live source separation, range and expiry tests passed");
}
