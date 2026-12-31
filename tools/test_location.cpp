#include "../device/main/live.h"
#include <cassert>
#include <cstring>
#include <string>

namespace {
std::string result,request;
int status=200;
int calls=0;
}
int live::get(const char* url,char* out,size_t cap) {
    request=url;
    ++calls;
    if(result.size()>=cap) return -1;
    std::strcpy(out,result.c_str());
    return status;
}

int main() {
    double lat=0,lon=0;
    char city[48]={};
    auto resolve=[&](const char* s){return live::resolve(s,lat,lon,city,sizeof city);};
    assert(resolve(" 37.64, -121.0 "));
    assert(lat==37.64 && lon==-121 && !std::strcmp(city,"37.6400, -121.0000"));
    assert(!resolve("91,0") && !resolve("0,181") && !resolve("nan,1") && !resolve("1,") && !resolve(""));
    assert(!live::resolve(live::autoLocation,lat,lon,city,sizeof city,true));
    assert(!calls);
    result=R"({"success":true,"city":"Escalon","latitude":37.79,"longitude":-121})";
    assert(resolve(live::autoLocation) && lat==37.79 && lon==-121 && !std::strcmp(city,"IP: Escalon"));
    assert(request=="https://ipwho.is/?fields=success,latitude,longitude,city");
    for(auto invalid:{R"({"success":false})",R"({"success":true,"latitude":100,"longitude":-121})",
                      R"({"success":true,"latitude":0,"longitude":0})","{}","[]","bad"}) {
        result=invalid;
        assert(!resolve(live::autoLocation) && lat==37.79 && lon==-121);
    }
    const std::string ca=R"({"name":"Modesto","country_code":"US","admin1":"California","latitude":37.6,"longitude":-121,"postcodes":["95358"]})";
    const std::string il=R"({"name":"Modesto","country_code":"US","admin1":"Illinois","latitude":39.5,"longitude":-89.9})";
    result=R"({"results":[)"+ca+"]}";
    assert(resolve("Modesto") && lat==37.6 && lon==-121 && !std::strcmp(city,"Modesto, CA"));
    assert(resolve("95358") && request.find("countryCode=US")!=std::string::npos);
    assert(!resolve("95359") && !resolve("Modesto, WA"));
    result=R"({"results":[)"+il+","+ca+"]}";
    assert(!resolve("Modesto"));
    int before=calls;
    assert(resolve(" Modesto , ca ") && lat==37.63910 && lon==-120.99688);
    assert(live::resolve("Escalon, California",lat,lon,city,sizeof city,true));
    assert(lat==37.79781 && lon==-120.99792);
    assert(!live::resolve("95358",lat,lon,city,sizeof city,true));
    assert(calls==before);
    assert(resolve("Modesto, Illinois") && lat==39.5);
    assert(!live::resolve("Modesto, CA",lat,lon,city,4));
    assert(!std::strcmp(city,"Modesto, IL") && lat==39.5);
    result=R"({"results":[{"name":"St. John's","country_code":"CA","latitude":47.56,"longitude":-52.71}]})";
    assert(resolve("St. John's") && request.find("name=St%2E%20John%27s&")!=std::string::npos);
    assert(!std::strcmp(city,"St. John's, CA"));
    status=429;
    assert(!resolve("St. John's"));
    status=200;
    for(auto text:{"{}","{bad}","[[[[[[[]]]]]]]",R"({"results":[{"name":"Test","country_code":"US","latitude":999,"longitude":1}]})",
                   R"({"results":[{"name":"Test","country_code":"US","latitude":null,"longitude":1}]})"}) {
        result=text;
        assert(!resolve("Test"));
    }
}
