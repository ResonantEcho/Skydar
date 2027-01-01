#pragma once
#include <atomic>
#include <cstring>

namespace updates {
inline constexpr char channel[] =
    "https://raw.githubusercontent.com/ResonantEcho/Skydar/experimental/lvgl-s3/updates/hosyond-s3.txt";
enum Result { Idle, Pending, Offline, Clock, Failed, Current, Newer, Ahead, Unavailable };
inline std::atomic<Result> state{Idle};

// Three two-digit fields and a candidate rank. Stable follows every RC.
inline int rank(const char* p) {
    auto number=[&](int limit) {
        if(*p<'0' || *p>'9') return -1;
        if(*p=='0' && p[1]>='0' && p[1]<='9') return -1;
        int value=0;
        do {
            value=10*value+(*p++-'0');
            if(value>limit) return -1;
        } while(*p>='0' && *p<='9');
        return value;
    };
    int base=0;
    for(int i=0;i<3;i++) {
        if(i && *p++!='.') return -1;
        int part=number(99);
        if(part<0) return -1;
        base=100*base+part;
    }
    int candidate=1000;
    if(!std::strncmp(p,"-rc.",4)) {
        p+=4;
        candidate=number(999);
        if(candidate<1) return -1;
    }
    if(*p && std::strcmp(p,"\n") && std::strcmp(p,"\r\n")) return -1;
    return base*1000+candidate;
}
inline Result compare(const char* installed,const char* published) {
    int local=rank(installed), remote=rank(published);
    if(local<0 || remote<0) return Failed;
    return remote>local?Newer:remote<local?Ahead:Current;
}
inline void request(bool online) {
    auto result=state.load();
    if(result!=Pending && result!=Unavailable) state=online?Pending:Offline;
}
inline const char* message(Result result) {
    switch(result) {
        case Idle: return "Check GitHub for a new version";
        case Pending: return "Checking GitHub...";
        case Offline: return "Connect to Wi-Fi and retry";
        case Clock: return "Waiting for time sync. Try again.";
        case Current: return "Up to date";
        case Newer: return "Update available. Install via USB.";
        case Ahead: return "Ahead of published version";
        case Unavailable: return "Restart display";
        default: return "Check failed. Try again.";
    }
}
}
