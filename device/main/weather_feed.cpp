#include "live.h"
#include "cJSON.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace live {
namespace {
using skydar::Conditions;

// These endpoints return objects with scalar fields and flat arrays only.
// Bound recursion before cJSON runs on the network task's small stack.
bool shallow(const char* text) {
    int depth=0;
    bool quoted=false;
    for(const char* p=text; *p; ++p) {
        if(quoted && *p=='\\' && p[1]) ++p;
        else if(*p=='"') quoted=!quoted;
        else if(!quoted && (*p=='[' || *p=='{')) { if(++depth>4) return false; }
        else if(!quoted && (*p==']' || *p=='}')) { if(--depth<0) return false; }
    }
    return depth==0 && !quoted;
}

const cJSON* field(const cJSON* node,const char* name) {
    return cJSON_GetObjectItemCaseSensitive(node,name);
}

bool parse(const char* payload,bool air,int64_t now,Conditions& out) {
    if(now<1700000000 || !shallow(payload)) return false;
    cJSON* root=cJSON_ParseWithOpts(payload,nullptr,true);
    if(!root) return false;
    Conditions tmp=out;
    const auto current=field(root,"current");
    const auto daily=field(root,"daily");
    bool valid=cJSON_IsObject(current);
    auto number=[&](const cJSON* item,double lo,double hi) {
        if(!cJSON_IsNumber(item) || !std::isfinite(item->valuedouble) ||
           item->valuedouble<lo || item->valuedouble>hi) {
            valid=false;
            return 0.0;
        }
        return item->valuedouble;
    };
    auto reading=[&](const char* key,int lo,int hi) {
        return int(std::lround(number(field(current,key),lo,hi)));
    };
    const auto stamp=int64_t(number(field(current,"time"),now-(air?10800:3600),now+300));
    if(air) {
        tmp.airTime=stamp;
        tmp.aqi=reading("us_aqi",0,1000);
        tmp.pm=number(field(current,"pm2_5"),0,5000);
        tmp.ozone=number(field(current,"ozone"),0,5000);
    } else {
        tmp.weatherTime=stamp;
        tmp.temp=reading("temperature_2m",-150,160);
        tmp.feels=reading("apparent_temperature",-200,220);
        tmp.humidity=reading("relative_humidity_2m",0,100);
        tmp.pressure=reading("pressure_msl",800,1100);
        tmp.wind=reading("wind_speed_10m",0,400);
        tmp.code=reading("weather_code",0,99);
        const double daylight=number(field(current,"is_day"),0,1);
        if(daylight!=0 && daylight!=1) valid=false;
        tmp.nightSky=daylight==0;
        // Open-Meteo uses the returned UTC offset for all seven local midnights.
        const auto offset=int64_t(number(field(root,"utc_offset_seconds"),-43200,50400));
        const int64_t today=(now+offset)/86400;
        auto array=[&](const char* name){
            auto a=field(daily,name);
            if(!cJSON_IsArray(a) || cJSON_GetArraySize(a)!=7) valid=false;
            return a;
        };
        const auto times=array("time"),highs=array("temperature_2m_max"),
                   lows=array("temperature_2m_min"),rain=array("precipitation_probability_max");
        static constexpr const char* days[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
        for(int i=0;valid && i<7;i++) {
            auto& day=tmp.days[i];
            const auto midnight=(today+i)*86400-offset;
            number(cJSON_GetArrayItem(times,i),midnight,midnight);
            // Unix epoch day zero was Thursday.
            std::strcpy(day.name,days[(today+i+4)%7]);
            double hi=number(cJSON_GetArrayItem(highs,i),-150,160);
            double lo=number(cJSON_GetArrayItem(lows,i),-150,160);
            if(hi<lo) valid=false;
            day.high=std::lround(hi);
            day.low=std::lround(lo);
            day.rain=std::lround(number(cJSON_GetArrayItem(rain,i),0,100));
        }
    }
    cJSON_Delete(root);
    if(valid) out=tmp;
    return valid;
}
} // namespace

// Store provider timestamps as Unix seconds (UTC), temperatures in F and wind in mph.
// Convert display units on a copy. A failed section retains its previous timestamp;
// true means both refreshed. Partial success keeps the usable section and
// schedules a shorter retry. Callers must clear both sections on a location change and check each age separately.
bool weather(double lat,double lon,Conditions& out) {
    if(!std::isfinite(lat) || !std::isfinite(lon) || std::abs(lat)>90 || std::abs(lon)>180 ||
       std::time(nullptr)<1700000000) return false;
    // Reuse one bounded response buffer on the single HTTPS worker.
    static char payload[4096];
    char url[480];
    int updated=0;
    for(int air=0;air<=1;air++) {
        int n=std::snprintf(url,sizeof url,air ?
            "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.5f&longitude=%.5f"
            "&timeformat=unixtime&current=us_aqi,pm2_5,ozone" :
            "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
            "&timezone=auto&timeformat=unixtime&temperature_unit=fahrenheit&wind_speed_unit=mph"
            "&current=temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,pressure_msl,weather_code,is_day"
            "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=7",
            lat,lon);
        payload[0]=0;
        if(n>0 && n<int(sizeof url) && get(url,payload,sizeof payload)==200 &&
           parse(payload,air,std::time(nullptr),out)) ++updated;
    }
    return updated==2;
}
} // namespace live
