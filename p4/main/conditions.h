#pragma once
#include <cstdint>
namespace skydar {
struct Day { char name[8]; int high,low,rain; };
struct Conditions {
    int temp,feels,humidity,wind,pressure,code;
    Day days[7];
    int aqi;
    double pm,ozone;
    int64_t weatherTime,airTime;
    bool nightSky=false;
};
constexpr Conditions sample{
    62,61,53,8,1019,0,
    {{"Mon",65,42,0},{"Tue",66,46,10},{"Wed",61,45,40},{"Thu",56,40,80},
     {"Fri",59,41,25},{"Sat",63,43,5},{"Sun",67,46,0}},
    38,6.8,60,0,0
};
inline const char* condition(int code) {
    if(code==0) return "Clear";
    if(code==1) return "Mostly clear";
    if(code==2) return "Partly cloudy";
    if(code==3) return "Overcast";
    if(code==45 || code==48) return "Fog";
    if(code>=51 && code<=57) return "Drizzle";
    if((code>=61 && code<=67)||(code>=80 && code<=82)) return "Rain";
    if((code>=71 && code<=77)||code==85||code==86) return "Snow";
    return code>=95?"Storms":"Unknown";
}
inline int category(int a) { return a<=50?0:a<=100?1:a<=150?2:a<=200?3:a<=300?4:5; }
}

