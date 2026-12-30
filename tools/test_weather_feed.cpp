// Compile as one translation unit to exercise the file-local parser with fixed times.
#include "../device/main/weather_feed.cpp"
#include <cassert>
#include <string>

namespace {
std::string forecast,quality;
int requests=0;
std::string makeForecast(int64_t now,int offset) {
    std::string data=R"({"utc_offset_seconds":)"+std::to_string(offset)+
        R"(,"current":{"time":)"+std::to_string(now)+
        R"(,"temperature_2m":63.7,"apparent_temperature":59.1,"relative_humidity_2m":62,)"
        R"("wind_speed_10m":8.9,"pressure_msl":1020,"weather_code":3,"is_day":0},"daily":{"time":[)";
    for(int i=0;i<7;i++) {
        if(i) data+=",";
        data+=std::to_string(((now+offset)/86400+i)*86400-offset);
    }
    return data+R"(],"temperature_2m_max":[75,69,64,73,81,86,91],)"
        R"("temperature_2m_min":[51,50,52,54,55,59,60],"precipitation_probability_max":[2,4,81,19,0,0,0]}})";
}
std::string makeAir(int64_t now) {
    return R"({"current":{"time":)"+std::to_string(now)+R"(,"us_aqi":48,"pm2_5":8.1,"ozone":42.9}})";
}
}
namespace live {
int get(const char* url,char* dst,size_t cap) {
    ++requests;
    bool air=std::strstr(url,"air-quality-api.")!=nullptr;
    assert(std::strstr(url,"latitude=37.64000&longitude=-121.00000"));
    assert(std::strstr(url,"timeformat=unixtime"));
    if(!air) {
        assert(std::strstr(url,"timezone=auto") && std::strstr(url,"temperature_unit=fahrenheit"));
        assert(std::strstr(url,"wind_speed_unit=mph") && std::strstr(url,"forecast_days=7"));
    }
    auto& text=air?quality:forecast;
    if(text.empty() || text.size()>=cap) return 503;
    std::strcpy(dst,text.c_str());
    return 200;
}
}

int main() {
    constexpr int64_t now=1735689600; // Wed 2025-01-01 00:00 UTC
    skydar::Conditions out{};
    for(int offset : {-43200,-28800,0,19800,50400}) {
        auto body=makeForecast(now,offset);
        assert(live::parse(body.c_str(),false,now,out));
        assert(out.nightSky);
        assert(!std::strcmp(out.days[0].name,offset<0?"Tue":"Wed"));
        assert(!std::strcmp(out.days[6].name,offset<0?"Mon":"Tue"));
        assert(out.temp==64 && out.wind==9 && out.days[2].rain==81 && out.days[6].high==91);
        assert(!live::parse(body.c_str(),false,now+3601,out));
        assert(!live::parse(body.c_str(),false,now-301,out));
        body.replace(body.find("51,50"),2,"99");
        assert(!live::parse(body.c_str(),false,now,out));
        assert(out.days[0].low==51);
    }
    for(const char* value : {"null","2","0.5","false"}) {
        auto body=makeForecast(now,0);
        body.replace(body.find("\"is_day\":0")+9,1,value);
        assert(!live::parse(body.c_str(),false,now,out) && out.nightSky);
    }
    auto day=makeForecast(now,0);
    day.replace(day.find("\"is_day\":0")+9,1,"1");
    assert(live::parse(day.c_str(),false,now,out) && !out.nightSky);
    day.erase(day.find(",\"is_day\":1"),11);
    assert(!live::parse(day.c_str(),false,now,out) && !out.nightSky);
    auto malformed=makeForecast(now,0);
    malformed.replace(malformed.find("75,69"),2,"null");
    assert(!live::parse(malformed.c_str(),false,now,out));
    assert(!live::parse("[[[[[{}]]]]]",false,now,out));
    assert(!live::parse((makeAir(now)+"!").c_str(),true,now,out));
    assert(!live::parse(makeAir(now-10801).c_str(),true,now,out));
    assert(!live::parse(makeAir(now+301).c_str(),true,now,out));
    assert(!live::weather(NAN,0,out) && !live::weather(0,200,out) && requests==0);
    out={};
    assert(!live::weather(37.64,-121,out));
    const int64_t stamp=std::time(nullptr);
    quality=makeAir(stamp);
    assert(!live::weather(37.64,-121,out));
    assert(out.airTime==stamp && out.pm==8.1 && out.aqi==48 && !out.weatherTime);
    quality="{}";
    // Select an offset with no midnight rollover during the test.
    forecast=makeForecast(stamp,stamp%86400>43200?-21600:21600);
    assert(!live::weather(37.64,-121,out));
    assert(out.weatherTime==stamp && out.airTime==stamp && out.ozone==42.9 && requests==6);
    quality=makeAir(stamp);
    assert(live::weather(37.64,-121,out) && requests==8);
}
