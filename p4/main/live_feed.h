#pragma once
#include "traffic.h"
#include <cstdint>

namespace skydar {
enum class FeedMode { Demo, Receiver, PublicSnapshot };
enum class LinkState { Waiting, Receiving, Offline };

// A transport/parser builds a batch privately. Each range retains the nearest
// 32 tracks independently, using the same geographic projection as the demo.
struct LiveBatch {
    Frame frames[3]{};
    LiveBatch() {
        for (int i=0;i<3;++i) frames[i].rangeNm=25<<i;
    }
    void observe(double centerLat, double centerLon, double lat, double lon,
                 float heading, float age, const char* callsign, int altitude,
                 const char* identity) {
        for (auto& f:frames)
            add(f,centerLat,centerLon,lat,lon,heading,age,callsign,altitude,identity);
    }
};

class LiveFeed {
    LiveBatch batch{};
    uint32_t receivedAt=0;
    bool received=false;
    LinkState state=LinkState::Waiting;
public:
    void reset() { batch=LiveBatch{}; received=false; state=LinkState::Waiting; }
    // Call on the UI owner task only after a complete validated response.
    // An empty valid response is different from transport/parser failure.
    void accept(const LiveBatch& response,uint32_t now) {
        batch=response; receivedAt=now; received=true; state=LinkState::Receiving;
    }
    void fail() { state=LinkState::Offline; }
    LinkState status() const { return state; }
    Frame frame(int index,uint32_t now,FeedMode mode) const {
        if(index<0 || index>2) index=1;
        Frame f{};
        f.rangeNm=25<<index;
        if(mode==FeedMode::Demo) return f;
        f.offline=state!=LinkState::Receiving;
        f.snapshot=mode==FeedMode::PublicSnapshot;
        if(!received) return f;
        // Unsigned elapsed seconds handles the monotonic counter wrapping.
        const uint32_t elapsed=now-receivedAt;
        f.snapshotAge=elapsed>300?301:static_cast<int>(elapsed);
        // LAN traffic should arrive every few seconds; mark a silent feed
        // offline even if the transport forgot to report a failure.
        if(mode==FeedMode::Receiver && elapsed>30) f.offline=true;
        if(elapsed>300) { f.offline=true; return f; }
        const Frame& input=batch.frames[index];
        for(int i=0;i<input.count && i<32;++i) {
            Target t=input.targets[i];
            t.ageSec+=static_cast<float>(elapsed);
            if(t.ageSec<=300 && t.ageSec>=0) f.targets[f.count++]=t;
        }
        return f;
    }
};
}
