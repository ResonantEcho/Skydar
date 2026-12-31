#pragma once
#include "live.h"
#include <cstdio>
namespace live {
// Hosyond personal test firmware. Standard remains a session override.
inline constexpr bool defaultPersonal=true;
struct Snapshot {
    double lat=0,lon=0;
    skydar::Conditions data{};
    skydar::Frame tracks{};
    int64_t fetched=0;
    char city[48]{};
    const char* status="Set location in Settings";
    char traffic[40]="Loading aircraft";
    int64_t retryAt=0;
    // Format in the reader's copy so the countdown continues during HTTPS calls.
    void countdown(int64_t now) {
        if(!retryAt) return;
        const auto left=retryAt-now;
        if(left<=0) std::snprintf(traffic,sizeof traffic,"Loading aircraft");
        else if(left>86400) std::snprintf(traffic,sizeof traffic,"Check clock");
        else if(left>3600) {
            const int minutes=int((left+59)/60);
            std::snprintf(traffic,sizeof traffic,"Retry in %dh %02dm",minutes/60,minutes%60);
        } else {
            std::snprintf(traffic,sizeof traffic,"Refresh in %d:%02d",int(left/60),int(left%60));
        }
    }
};
void start(const char* location);
void change(const char* location);
void selectSource(bool personal);
void read(Snapshot& out);
}
