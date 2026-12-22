#include "readsb.h"
#include <cassert>
#include <cstring>
int main() {
    skydar::Frame f;
    auto data=R"({"now":1800000000,"aircraft":[{"hex":"abc123","lat":0.1,"lon":0,"track":100,"seen_pos":2,"alt_baro":3000},{"flight":"bad"}]})";
    auto check=[&](double lag){return skydar::decode(f,data,strlen(data),0,0,1800000000+lag);};
    assert(check(4) && f.count==1 && f.targets[0].ageSec==6);
    assert(!strcmp(f.targets[0].callsign,"abc123"));
    const char* twins=R"({"now":1800000000,"aircraft":[{"hex":"aaa001","flight":"SAME","lat":0.1,"lon":0,"track":100,"seen_pos":2,"alt_baro":3000},{"hex":"aaa002","flight":"SAME","lat":0.2,"lon":0,"track":100,"seen_pos":2,"alt_baro":3000}]})";
    assert(skydar::decode(f,twins,strlen(twins),0,0,1800000000));
    assert(f.count==2 && strcmp(f.targets[0].identity,f.targets[1].identity));
    assert(check(4));
    assert(!check(31) && !check(-6) && f.count==1);
    assert(!skydar::decode(f,data,6,0,0,1800000000));
    assert(!skydar::decode(f,data,262145,0,0,1800000000));
}
