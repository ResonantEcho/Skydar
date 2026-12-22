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
    auto api = R"({"now":1800000000500,"ac":[{"hex":"a1b2c3","flight":"TEST123","lat":0,"lon":0.1,"track":90,"seen_pos":1.5,"alt_baro":2500}]})";
    auto pub = [&](const char* json, double when) {
        return skydar::decodePublic(f,json,strlen(json),0,0,when);
    };
    assert(pub(api,1800000002) && f.count==1 && f.targets[0].ageSec==3);
    assert(f.snapshot && f.snapshotAge==1);
    assert(!strcmp(f.targets[0].callsign,"TEST123"));
    assert(!pub(api,1800000031) && !pub(api,1799999995));
    assert(!pub(data,1800000000) && !pub(R"({"ac":[]})",1800000000));
    assert(!skydar::decodePublic(f,api,262145,0,0,1800000002) && f.count==1);
    assert(!skydar::decode(f,api,strlen(api),0,0,1800000002));
    assert(pub(R"({"now":1800000000,"ac":[]})",1800000000) && !f.count);
}
