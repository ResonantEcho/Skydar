#include "parse.h"
#include <cassert>
#include <fstream>
#include <string>
#include <iterator>

int main(int argc, char** argv) {
    using namespace skydar;
    Conditions d{};
    constexpr auto now=1798160400;
    const char* air=R"({"current":{"time":1798160400,"us_aqi":58,"pm2_5":8.6,"ozone":25}})";
    std::string weather=R"({
      "current":{"time":1798160400,"temperature_2m":47.1,"apparent_temperature":41.1,
      "relative_humidity_2m":61,"wind_speed_10m":6.1,"pressure_msl":1021.5,"weather_code":3},
      "daily":{"time":[1798099200,1798185600,1798272000,1798358400,1798444800,1798531200,1798617600],
      "temperature_2m_max":[50,51,52,53,54,55,56],"temperature_2m_min":[30,31,32,33,34,35,36],
      "precipitation_probability_max":[10,20,30,40,50,60,70]}})";
    assert(decode(air,true,now,d) && d.aqi==58 && d.pm==8.6);
    assert(decode(weather.c_str(),false,now,d) && d.aqi==58 && d.temp==47);
    assert(!strcmp(d.days[0].name,"Thu") && d.days[6].rain==70);
    assert(!decode(air,true,now+10801,d));
    assert(!decode(air,true,now-301,d));
    assert(!decode(weather.c_str(),false,now+3601,d));
    assert(!decode("{}",false,now,d) && !decode("{",true,now,d));
    assert(!decode((weather+"x").c_str(),false,now,d));
    for(auto value:{"null","101","-1","1e500","\"20\""}) {
        auto bad=weather;
        bad.replace(bad.find("70]"),2,value);
        assert(!decode(bad.c_str(),false,now,d) && d.days[6].rain==70);
    }
    assert(category(50)==0 && category(51)==1 && category(101)==2 && category(301)==5);
    if(argc==3) for(int i=1;i<=2;i++) {
        std::ifstream f(argv[i]);
        std::string response((std::istreambuf_iterator<char>(f)),{});
        assert(decode(response.c_str(),i==2,time(nullptr),d));
    }
    puts("Weather and AQI tests passed");
}
