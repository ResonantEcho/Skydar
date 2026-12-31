// Host latency benchmark. Build with the test_settings.cpp include paths and
// production optimization, without sanitizers. No Wi-Fi, flash or LCD I/O.
// Compare both builds on the same machine. Timings do not predict S3 FPS.
#include "../device/main/settings.cpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace live {
Snapshot sampleFeed;
void start(const char*) {}
void read(Snapshot& out) {out=sampleFeed;}
void change(const char*) {}
void selectSource(bool) {}
}
namespace net {
Status connection;
void start() {}
void read(Status& out) {out=connection;}
bool scan() {return false;}
bool join(const char*,const char*) {return false;}
bool save() {return false;}
bool forget() {return false;}
bool reconnect() {return false;}
}
namespace prefs {
Values load() {
    Values v{};
    std::strcpy(v.location,"Modesto, CA");
    return v;
}
void backlight(int) {}
bool save(const Values&) {return false;}
bool reset() {return false;}
bool validLocation(const char*) {return false;}
}

namespace {
using Clock=std::chrono::steady_clock;
uint16_t buffers[2][800*480]{};
unsigned frameNumber=0;
void check(bool ok,const char* message) {
    if(ok) return;
    std::fprintf(stderr,"Benchmark fixture failed: %s\n",message);
    std::exit(1);
}
void fixture() {
    auto& m=live::sampleFeed;
    m.data=skydar::sample;
    m.data.code=61;
    m.lat=37.63910;
    m.lon=-120.99688;
    m.status=nullptr;
    std::strcpy(m.city,"Modesto, CA");
    m.tracks.rangeNm=100;
    m.tracks.snapshotAge=0;
    for(int i=0;i<12;++i) {
        char label[12];
        std::snprintf(label,sizeof label,"SIM%03d",i);
        double a=i*3.14159265359/6;
        check(skydar::add(m.tracks,m.lat,m.lon,m.lat+0.25*std::sin(a),
                          m.lon+0.30*std::cos(a),i*30,2,label,2000+3000*i,
                          label,120+i*31,i%2?"C172":"B738"),"fixture aircraft");
    }
    net::connection.state=net::Online;
    std::strcpy(net::connection.saved,"Test Wi-Fi");
    device_init();
    display_ready();
}
void touch(int x,int y) {release_touch(x,y,x,y);}
void render() {
    render_frame(buffers[frameNumber%2],10000+frameNumber*25);
    ++frameNumber;
}
void fresh() {
    auto& m=live::sampleFeed;
    m.data.weatherTime=m.data.airTime=m.fetched=std::time(nullptr);
}
// FNV-1a over the last frame, outside the timed region. Check that both
// framebuffer destinations are consumed even when a screen is static.
unsigned digest() {
    unsigned h=2166136261u;
    for(const auto& frame:buffers) for(auto pixel:frame) h=(h^pixel)*16777619u;
    return h;
}
template<typename F>
void measure(const char* name,int samples,F action) {
    std::vector<double> us;
    us.reserve(samples);
    constexpr int warmup=12;
    for(int i=0;i<samples+warmup;i++) {
        fresh();
        if(!std::strcmp(name,"radar_first")) {
            // Prime both back buffers with no selected aircraft outside timing.
            ui.radar.key[0]=0;
            render();
            render();
        }
        auto begin=Clock::now();
        action(i);
        render();
        auto end=Clock::now();
        if(i>=warmup) us.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
    }
    std::sort(us.begin(),us.end());
    std::printf("%s,%d,%.2f,%.2f,%.2f,%08x\n",name,samples,
                us[(samples-1)/2],us[(samples*95+99)/100-1],us.back(),digest());
}
void idle(int) {}
}
int main() {
    fixture();
    fresh();
    render();
    check(screen==Home && ui.page==skydar::Radar && ui.radar.f.count==12,"radar");
    if(std::getenv("SKYDAR_VERIFY")) {
        // Alternate real LCD destinations. Compare every cached result with
        // a forced redraw, including digit changes, staleness and expiry.
        const auto& plane=ui.radar.f.targets[0];
        touch(plane.x,plane.y);
        check(skydar::hdSelected(ui.radar.f,ui.radar.key)==0,"selection before aging");
        static uint16_t expected[800*480];
        for(int i=0;i<620;i++) {
            auto* pixels=buffers[i%2];
            unsigned ms=10000+i*25;
            pref.night=i>=310;
            int age=i%310;
            auto& cache=motion::frame(pixels);
            fresh();
            live::sampleFeed.fetched-=age;
            auto clock=live::sampleFeed.fetched+age;
            render_frame(pixels,ms);
            std::memcpy(expected,pixels,sizeof expected);
            cache.sweep.ready=false;
            render_frame(pixels,ms);
            if(std::time(nullptr)!=clock) { --i; continue; }
            check(!std::memcmp(expected,pixels,sizeof expected),"cached frame differs");
        }
        int partialFrames=0, peakTiles=0;
        for(int i=0;i<240;i++) {
            auto* pixels=buffers[i%2];
            auto& cache=motion::frame(pixels);
            unsigned ms=30000+i*26;
            pref.night=i>=120;
            showMap=i%80<50;
            fresh();
            auto& feed=live::sampleFeed;
            feed.tracks.count=12-i%4;
            for(int j=0;j<12;j++) {
                auto& target=feed.tracks.targets[j];
                target.x=210+(i*3+j*7)%60;
                target.y=210+(i+j*13)%60;
                target.military=(i+j)%3==0;
                target.ageSec=i%11==0?181:2;
                target.heading=(i*4+j*23)%360;
            }
            std::strcpy(ui.radar.key,i%40<5?"":feed.tracks.targets[i%8].identity);
            render_frame(pixels,ms);
            partialFrames+=cache.partial;
            peakTiles=std::max(peakTiles,cache.overlay.count);
            check(cache.overlay.valid,"unexpected tile overflow");
            std::memcpy(expected,pixels,sizeof expected);
            cache.sweep.ready=false;
            render_frame(pixels,ms);
            if(std::time(nullptr)!=feed.fetched) { --i; continue; }
            check(!std::memcmp(expected,pixels,sizeof expected),"moving aircraft mismatch");
        }
        check(partialFrames>190,"overlay fast path missing");
        std::printf("Moving radar partial frames %d, peak tiles %d\n",partialFrames,peakTiles);
        std::puts("Verified radar redraws");
        return 0;
    }
    std::puts("scenario,frames,median_us,p95_us,max_us,frame_pair_digest");
    measure("radar_steady",800,idle);
    measure("radar_tick",240,[](int i){live::sampleFeed.fetched-=i%60;});
    // Simulate age changes once per second of emulated 25 ms frames.
    measure("radar_aging",800,[](int i){live::sampleFeed.fetched-=i/40;});
    measure("radar_positions",240,[](int i){
        for(int j=0;j<12;j++) {
            auto& t=live::sampleFeed.tracks.targets[j];
            t.x+=i%5==0?-4:1;
            t.heading=(i+j*30)%360;
        }
    });
    measure("radar_first",120,[](int){
        const auto& p=ui.radar.f.targets[0];
        touch(p.x,p.y);
    });
    check(skydar::hdSelected(ui.radar.f,ui.radar.key)==0,"first tap");
    // Cycle three identities. Two would let each physical buffer reuse its
    // previous selection, hiding the cost of repainting the details.
    measure("radar_select",240,[](int i){
        const auto& p=ui.radar.f.targets[i%3];
        touch(p.x,p.y);
    });
    check(skydar::hdSelected(ui.radar.f,ui.radar.key)==2,"selection");
    touch(565,417);
    measure("traffic",240,idle);
    check(screen==Traffic,"traffic");
    touch(52,26);
    render();
    touch(706,420);
    measure("weather",240,idle);
    check(screen==Home && ui.page==skydar::Weather,"weather");
    touch(45,440);
    render();
    touch(765,33);
    measure("settings",240,idle);
    check(screen==Menu,"settings");
    unsigned menuDigest=digest();
    std::strcpy(net::connection.ip,"192.0.2.1");
    render(); render();
    check(digest()!=menuDigest,"menu address update");
    net::connection.ip[0]=0;
    render(); render();
    check(digest()==menuDigest,"menu address reset");
    measure("settings_transition",240,[](int i){
        if(i%2) touch(50,30);
        else touch(300,273);
    });
    check(screen==Menu,"return from options");
    touch(300,273);
    measure("options",240,idle);
    check(screen==Options,"options");
}
