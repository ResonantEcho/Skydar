#pragma once
#include "traffic.h"
#include <cstring>

namespace skydar {
// The left square shares the original 480 x 480 coordinate space.
inline int hdPick(const Frame& f, int x, int y) { return pick(f,x,y); }

inline int hdSelected(const Frame& f, const char* identity) {
    if (!identity || !*identity) return -1;
    int found=-1;
    for(int i=0;i<f.count && i<32;i++) {
        if(std::strncmp(f.targets[i].identity,identity,sizeof f.targets[i].identity)) continue;
        if(found>=0) return -1;
        found=i;
    }
    return found;
}
}
