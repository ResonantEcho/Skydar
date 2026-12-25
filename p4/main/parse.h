#pragma once
#include "conditions.h"
#include "cJSON.h"
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstring>
namespace skydar {
// Validate the entire response before replacing the last known snapshot.
inline bool decode(const char* json,bool air,int64_t now,Conditions& dest) {
    auto root=cJSON_ParseWithOpts(json,nullptr,true);
    if(!root) return false;
    Conditions next=dest;
    bool ok=true;
    auto field=[](const cJSON* o,const char* key){return cJSON_GetObjectItemCaseSensitive(o,key);};
    auto current=field(root,"current");
    auto daily=field(root,"daily");
    auto read=[&](const char* key,int lo,int hi,int i=-1) {
        auto item=i<0?field(current,key):cJSON_GetArrayItem(field(daily,key),i);
        if(!cJSON_IsNumber(item)||!std::isfinite(item->valuedouble)||
           item->valuedouble<lo||item->valuedouble>hi) { ok=false;return 0.0; }
        return item->valuedouble;
    };
    auto ts=int64_t(read("time",0,2147483647));
    if(ts>now+300 || now-ts>(air?10800:3600)) ok=false;
    if(air) {
        next.airTime=ts;
        next.aqi=std::lround(read("us_aqi",0,1000));
        next.pm=read("pm2_5",0,5000);
        next.ozone=read("ozone",0,5000);
    } else {
        next.weatherTime=ts;
        next.temp=std::lround(read("temperature_2m",-150,160));
        next.feels=std::lround(read("apparent_temperature",-200,220));
        next.wind=std::lround(read("wind_speed_10m",0,400));
        next.humidity=std::lround(read("relative_humidity_2m",0,100));
        next.pressure=std::lround(read("pressure_msl",800,1100));
        next.code=int(read("weather_code",0,99));
        time_t previous=0;
        for(int i=0;i<7;i++) {
            auto& d=next.days[i];
            time_t t=time_t(read("time",0,2147483647,i));
            if(i==0 ? (t>now || now-t>90000) : (t-previous<82800 || t-previous>90000)) ok=false;
            previous=t;
            // Pacific midnight in UTC is 07:00 or 08:00 on the same date.
            struct tm date{};
            if(!gmtime_r(&t,&date) || !strftime(d.name,sizeof d.name,"%a",&date)) ok=false;
            d.high=std::lround(read("temperature_2m_max",-150,160,i));
            d.low=std::lround(read("temperature_2m_min",-150,160,i));
            d.rain=std::lround(read("precipitation_probability_max",0,100,i));
            if(d.high<d.low) ok=false;
        }
    }
    cJSON_Delete(root);
    if(ok) dest=next;
    return ok;
}
}
