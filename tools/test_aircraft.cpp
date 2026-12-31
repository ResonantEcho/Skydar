#include "../device/main/aircraft.cpp"
#include <cassert>
#include <string>

int main() {
    constexpr double now = 1800000000;
    skydar::Frame f{};
    auto parse = [&](const std::string& body) {
        return live::decode(body.c_str(), 0, 0, now, f);
    };
    const std::string header = R"({"now":1799999997000, "ac" : [)";
    const std::string row = R"({"hex":"abc123","flight":" SK123  ","lat":0,"lon":1,"alt_baro":10000,"track":360,"seen_pos":1.5,"notes":"[]},\"","mlat":["lat","lon"]})";
    assert(parse(header + row + R"(],"total":1})"));
    assert(f.snapshot && !f.demo && !f.offline && f.count == 1);
    assert(f.rangeNm == 100 && f.snapshotAge == 3);
    auto& a = f.targets[0];
    assert(a.heading == 0 && a.ageSec == 4.5 && a.altitudeFt == 10000);
    assert(!std::strcmp(a.callsign,"SK123") && !std::strcmp(a.identity,"abc123"));
    assert(a.groundSpeedMph==-1);
    assert(!*a.typeCode);
    assert(parse(header + row.substr(0,row.size()-1) + R"(,"t":"B738"}]})"));
    assert(!std::strcmp(a.typeCode,"B738"));
    assert(parse(header + row.substr(0,row.size()-1) + R"(,"t":"c750"}]})"));
    assert(!std::strcmp(a.typeCode,"C750"));
    assert(parse(header + row.substr(0,row.size()-1) + R"(,"t":"ABCDE"}]})"));
    assert(!*a.typeCode);
    auto metadata = [&](const char* fields) {
        assert(parse(header+row.substr(0,row.size()-1)+","+fields+"}]}") && f.count==1);
    };
    metadata(R"("r":"D-ABCD","category":"A7","baro_rate":-768,"geom_rate":64,"dbFlags":5)");
    assert(!std::strcmp(a.registration,"D-ABCD") && !std::strcmp(a.category,"A7"));
    assert(a.verticalFpm==-768 && a.military);
    metadata(R"("r":"N12345678901","category":"B6","baro_rate":0,"geom_rate":-64,"dbFlags":2)");
    assert(!std::strcmp(a.registration,"N12345678901") && !std::strcmp(a.category,"B6"));
    assert(a.verticalFpm==0 && !a.military);
    metadata(R"("r":"N123456789012","category":"A88","baro_rate":null,"geom_rate":128,"dbFlags":1)");
    assert(!*a.registration && !*a.category && a.verticalFpm==128 && a.military);
    for (auto fields : {R"("r":"X?","category":"A","baro_rate":1.2,"dbFlags":1.5)",
                        R"("r":"-","category":"A8","geom_rate":1e300,"dbFlags":-1)",
                        R"("r":false,"category":"Z4","baro_rate":"0","dbFlags":4294967297)",
                        R"("r":null,"category":null,"baro_rate":-32769,"dbFlags":"1")",
                        R"("flight_id":"MIL")"}) {
        metadata(fields);
        assert(!*a.registration && !*a.category && a.verticalFpm==99999 && !a.military);
    }
    auto speed = [&](const char* value, int expected) {
        auto record = row.substr(0,row.size()-1) + R"(,"gs":)" + value + "}";
        assert(parse(header+record+"]}") && f.count==1 && a.groundSpeedMph==expected);
    };
    speed("445.7",513);
    speed("100.49",116);
    speed("100",115);
    speed("5000",5754);
    speed("5001",-1);
    speed("0",0);
    speed("null",-1);
    speed("-1",-1);
    speed("1e300",-1);
    speed(R"("123")",-1);
    assert(a.x == 366 && a.y == 240);
    assert(!parse(header + row + ",]}"));
    assert(!parse(header + row + "]"));
    assert(!parse(header + row + "]}x"));
    assert(!parse(header + row + R"(],"total":0})"));
    assert(!parse(header + row + R"(],"ac":[]})"));
    assert(!parse(header + R"({"junk":)" + std::string(8192,' ') + "1}]}"));
    assert(!parse(header + R"({"junk":[[[[[[[1]]]]]]]}]})"));
    assert(!parse(R"({"now":1799999969,"ac":[]})"));
    assert(!parse(R"({"now":1800000006,"ac":[]})"));
    assert(!parse(R"({"ac":[]})"));
    assert(f.count == 1);
    assert(parse(R"({"ac":[],"now":1800000000})") && f.count == 0);
    for (const auto& pair : {std::pair{"360","null"}, {"abc123","badhex"},
                             {"1.5","299"}, {"10000","1e300"}, {"1.5","-1"},
                             {"1,","2,"}, {"\"lat\"","\"ignore\""}}) {
        std::string bad = row;
        bad.replace(bad.find(pair.first), std::strlen(pair.first), pair.second);
        assert(parse(header + bad + "]}") && f.count == 0);
    }
    std::string body = header;
    for (int i=40;i>=1;i--) {
        char buf[200];
        std::snprintf(buf,sizeof buf,R"({"hex":"~%06x","lat":%.2f,"lon":0,"alt_baro":123,"track":90,"seen_pos":1,"baro_rate":%d})",i,i/100.,i);
        body += buf;
        if (i>1) body += ',';
    }
    assert(parse(body + "]}") && f.count == 32);
    assert(!std::strcmp(f.targets[0].callsign,"~000001"));
    assert(!std::strcmp(f.targets[31].callsign,"~000020"));
    for(int i=0;i<32;i++) assert(f.targets[i].verticalFpm==i+1);
}
