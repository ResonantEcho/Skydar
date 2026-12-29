#pragma once
#include "live.h"
namespace live {
struct Snapshot {
    skydar::Conditions data{};
    skydar::Frame tracks{};
    int64_t fetched=0;
    char city[48]{};
    const char* status="Set location in Settings";
    const char* traffic="Loading aircraft";
};
void start(const char* location);
void change(const char* location);
void read(Snapshot& out);
}
