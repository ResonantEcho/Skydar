#pragma once
#include "station.h"
#include "visuals.h"

// Written and read only by the display task. Keep the last continuous
// awake Radar session visible until a new session has warmed both buffers.
namespace timing {
enum Path { Sweep, Update, Full };
struct Stats {
    unsigned render=0,errors=0,gapRepeats=0;
    Path worst=Sweep;
    bool fresh=false;
    unsigned frames=0, repeats=0, elapsed=0, gap=0, peaks[3]{}, full=0;
};
struct Meter {
    Stats last{};
    unsigned warm=0,previous=0,baseline=0;
    Path path=Sweep;
    bool separate=true;
    unsigned errorBase=0;
    int64_t previousFeed=0;
    void sample(bool radar,unsigned start,unsigned end,unsigned repeated,unsigned errors=0,int64_t fetched=0) {
        if(!radar) { warm=0; return; }
        if(warm<2) {
            ++warm;
            previous=end;
            baseline=repeated;
            errorBase=errors;
            previousFeed=fetched;
            return;
        }
        if(warm==2) { last={}; ++warm; }
        const unsigned gap=end-previous;
        previous=end;
        if(gap>last.gap) {
            last.worst=path;
            last.render=end-start;
            last.gapRepeats=repeated-baseline;
            last.fresh=fetched && fetched!=previousFeed;
        }
        previousFeed=fetched;
        last.errors+=errors-errorBase;
        errorBase=errors;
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
        for(int x:{22,560}) glass(c,x,68,218,217,14);
        c.text(38,82,"RADAR",16,aqua);
        row(38,112,"Duration",last.elapsed/1000000," s");
        row(38,138,"FPS",unsigned(last.frames*1000000ULL/last.elapsed),"");
        row(38,164,"Repeats",last.repeats,"");
        row(38,190,"Max gap",ms(last.gap)," ms");
        row(38,216,"Touch errors",last.errors,"");
        c.text(38,242,separate?"Touch worker":"Touch fallback",16,separate?aqua:gold);
        c.text(576,82,"PEAK RENDER",16,aqua);
        row(576,112,"Sweep",ms(last.peaks[Sweep])," ms");
        row(576,138,"Update",ms(last.peaks[Update])," ms");
        row(576,164,"Full",ms(last.peaks[Full])," ms");
        row(576,190,"Full draws",last.full,"");
        const char* names[]={"Sweep","Update","Full"};
        char detail[48];
        std::snprintf(detail,sizeof detail,"Gap: %s %u ms",names[last.worst],ms(last.render));
        c.text(576,216,detail,16,muted);
        std::snprintf(detail,sizeof detail,"%u repeats%s",last.gapRepeats,last.fresh?" / Feed":"");
        c.text(576,242,detail,16,last.fresh?gold:muted);
    }
};
inline Meter meter;
}
