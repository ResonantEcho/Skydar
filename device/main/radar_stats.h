#pragma once
#include "station.h"
#include "visuals.h"

// Written and read only by the display task. Keep the last continuous
// awake Radar session visible until a new session has warmed both buffers.
namespace timing {
enum Path { Sweep, Update, Full };
struct Stats {
    unsigned frames=0, repeats=0, elapsed=0, gap=0, peaks[3]{}, full=0;
};
struct Meter {
    Stats last{};
    unsigned warm=0,previous=0,baseline=0;
    Path path=Sweep;
    void sample(bool radar,unsigned start,unsigned end,unsigned repeated) {
        if(!radar) { warm=0; return; }
        if(warm<2) {
            ++warm;
            previous=end;
            baseline=repeated;
            return;
        }
        if(warm==2) { last={}; ++warm; }
        const unsigned gap=end-previous;
        previous=end;
        last.repeats+=repeated-baseline;
        baseline=repeated;
        last.elapsed+=gap;
        ++last.frames;
        last.gap=std::max(last.gap,gap);
        last.peaks[path]=std::max(last.peaks[path],end-start);
        if(path==Full) ++last.full;
        if(last.elapsed>=1800000000u) warm=2; // bound counters to 30 minutes
    }
    void draw(Canvas& c) const {
        using namespace sky;
        if(!last.elapsed) return;
        auto row=[&](int x,int y,const char* name,unsigned value,const char* unit){
            char buf[36];
            std::snprintf(buf,sizeof buf,"%s %u%s",name,value,unit);
            c.text(x,y,buf,16,ice);
        };
        auto ms=[](unsigned us){return us/1000+(us%1000>=500);};
        for(int x:{22,560}) glass(c,x,68,218,160,14);
        c.text(38,82,"RADAR",16,aqua);
        row(38,112,"Duration",last.elapsed/1000000," s");
        row(38,138,"FPS",unsigned(last.frames*1000000ULL/last.elapsed),"");
        row(38,164,"Repeats",last.repeats,"");
        row(38,190,"Max gap",ms(last.gap)," ms");
        c.text(576,82,"PEAK RENDER",16,aqua);
        row(576,112,"Sweep",ms(last.peaks[Sweep])," ms");
        row(576,138,"Update",ms(last.peaks[Update])," ms");
        row(576,164,"Full",ms(last.peaks[Full])," ms");
        row(576,190,"Full draws",last.full,"");
    }
};
inline Meter meter;
}
