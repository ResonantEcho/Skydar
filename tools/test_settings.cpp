// Run the device UI against fake network and preference providers.
#include "../device/main/settings.cpp"
#include <cassert>
namespace live {
Snapshot mock;
void start(const char*) {}
void change(const char*) {mock={};}
bool activePersonal=defaultPersonal;
void selectSource(bool value) {activePersonal=value;mock.tracks={};mock.fetched=0;}
void read(Snapshot& out){out=mock;}
}
namespace net {
Status fake{};
bool persisted=false;
void start() {}
void read(Status& out){out=fake;}
bool scan(){return true;}
bool join(const char* ssid,const char* pass) {
    assert(!std::strcmp(ssid,"Home Wi-Fi"));
    assert(std::strlen(pass)==8);
    fake.state=Joining;
    std::strcpy(fake.ssid,ssid);
    return true;
}
bool save(){ persisted=fake.canSave; return persisted; }
bool forget(){ persisted=false; fake={};return true; }
bool reconnect(){return true;}
}
namespace prefs {
Values current{};
int pwm;
Values load(){return current;}
bool save(const Values& v){current=v;return true;}
bool reset(){current={};return true;}
void backlight(int b){pwm=b;}
bool validLocation(const char* s){return *s;}
}
static uint16_t image[480*800];
static unsigned ms;
static void draw() {
    render_frame(image,++ms);
}
static void tapAt(int x,int y){
    release_touch(x,y,x,y);
    draw();
}
#ifdef PREVIEW
static void capture(){
    std::printf("P6\n800 480\n255\n");
    for(auto p:image) {
        std::putchar(p>>8&248);std::putchar(p>>3&252);std::putchar((p&31)<<3);
    }
}
#else
static void capture(){}
#endif
int main(){
    {
        timing::Meter meter;
        meter.sample(true,1,2,0);
        meter.sample(true,3,0xfffffff0u,0xffffffffu);
        meter.path=timing::Update;
        meter.sample(true,8,20,1,3,1234);
        assert(meter.last.fresh && meter.last.gapRepeats==2 && meter.last.errors==3);
        assert(meter.last.worst==timing::Update && meter.last.render==12);
        assert(meter.last.frames==1 && meter.last.repeats==2 && meter.last.gap==36);
        assert(meter.last.peaks[timing::Update]==12);
        meter.sample(false,25,26,50);
        assert(meter.last.frames==1);
        for(unsigned i=0;i<3;++i) meter.sample(true,100+i*100,150+i*100,90);
        assert(meter.last.frames==1 && !meter.last.repeats && meter.last.gap==100);
    }
    {
        static uint16_t backing[Overlay::capacity*128];
        static Overlay layer;
        layer.saved=backing;
        layer.reset();
        Canvas tileCanvas{image,false,&layer};
        for(int i=0;i<800*480;++i) image[i]=uint16_t(i);
        for(int pass=0;pass<8;++pass) {
            int y=pass%4<2?0:240;
            tileCanvas.box(0,y,800,240,0xff00ff);
            assert(layer.valid && layer.count==1500);
            if(pass%2) assert(layer.copies==0);
            layer.restore(image);
            for(int i=0;i<800*480;++i) assert(image[i]==uint16_t(i));
        }
        layer.capture(image,0,0,800,480);
        assert(!layer.valid && layer.count==Overlay::capacity);
        layer.reset();
        assert(layer.valid && !layer.count);
        std::memset(image,0,sizeof image);
    }
    assert(!std::strcmp(specs::nameFor("B752"),"Boeing 757-200"));
    assert(!std::strcmp(specs::nameFor("C750"),"Cessna Citation X"));
    assert(!std::strcmp(specs::nameFor("ZZZZ"),"Unknown model"));
    assert(!std::strcmp(specs::nameFor(""),"Model unavailable"));
    const char* last="";
    for(auto& entry:types::names) {
        assert(std::strcmp(last,entry.code)<0 && std::strlen(entry.code)<=4);
        assert(!specs::find(entry.code) && specs::nameFor(entry.code)==entry.name);
        assert(Canvas::width(entry.name,16)<=196 && Canvas::width(entry.name,18)<=280);
        last=entry.code;
    }
    assert(Canvas::width("More Info",16)<=82);
    static_assert(sky::targetColor(9999,false,false)==sky::aqua);
    static_assert(sky::targetColor(10000,false,false)==0x61b5ff);
    static_assert(sky::targetColor(29999,false,false)==0x61b5ff);
    static_assert(sky::targetColor(30000,false,false)==sky::violet);
    static_assert(sky::targetColor(30000,true,false)==sky::gold);
    static_assert(sky::targetColor(30000,true,true)==sky::coral);
    assert(Canvas::width("000",21)==39 && Canvas::width("M",17)==10);
    assert(Canvas::width("100,000 ft",17)<=121);
    static_assert(sky::miles(25)>28.76 && sky::miles(25)<28.77);
    live::Snapshot waiting{};
    waiting.retryAt=100000;
    waiting.countdown(99821);
    assert(!std::strcmp(waiting.traffic,"Refresh in 2:59"));
    waiting.countdown(13600);
    assert(!std::strcmp(waiting.traffic,"Retry in 24h 00m"));
    waiting.countdown(100000);
    assert(!std::strcmp(waiting.traffic,"Loading aircraft"));
    // Day and night effects animate inside the landscape only.
    static uint16_t before[800*480];
    Canvas testCanvas{image};
    // Every sweep angle must cleanly restore the original scope on each buffer.
    static uint16_t second[800*480];
    for(bool night:{false,true}) {
        static motion::Sweep sweeps[2];
        Canvas frames[2]={{image,night},{second,night}};
        std::fill_n(before,800*480,frames[0].ink(0x102b3b));
        for(auto& frame:frames) std::memcpy(frame.pixels,before,sizeof before);
        for(unsigned i=0;i<800;i++) {
            auto& frame=frames[i%2];
            auto& sweep=sweeps[i%2];
            sweep.paint(frame,sky::sweep(i*25));
            assert(sweep.ready && sweep.used>9500 && sweep.used<14000);
            assert(std::memcmp(frame.pixels,before,sizeof before)!=0);
            sweep.restore(frame);
            assert(!std::memcmp(frame.pixels,before,sizeof before));
        }
    }
    skydar::Station testWeather{};
    testWeather.page=skydar::Weather;
    for(int code:{0,1,2,3,45,48,51,57,61,65,67,71,75,77,80,82,85,86,95,96,99}) {
        for(bool night:{false,true}) {
            testWeather.data.code=code;
            testWeather.data.nightSky=night;
            sky::draw(testCanvas,testWeather,0,false,false,nullptr,0);
            std::memcpy(before,image,sizeof image);
            sky::draw(testCanvas,testWeather,0,false,false,nullptr,1050);
            int changed=0;
            for(int i=0;i<800*480;i++) if(before[i]!=image[i]) {
                assert(i%800>=20 && i%800<388 && i/800>=80 && i/800<303);
                ++changed;
            }
            assert((changed>0)==(code>=51));
        }
    }
    auto& f=net::fake;
    f.count=4;
    f.aps[0]={"Home Wi-Fi",-42,true};
    f.aps[1]={"Workshop",-59,true};
    f.aps[2]={"Guest",-71,false};
    f.aps[3]={"Office",-78,true};
    std::strcpy(f.message,"Choose a network");
    device_init();display_ready();draw();
    assert(showIntro && intro::duration==5200 && ui.radar.f.rangeNm==25);
    tapAt(715,40);assert(showIntro && first);
    ms=intro::duration-2;draw();assert(showIntro);
    draw();assert(!showIntro);
    assert(screen==Networks);capture();
    tapAt(150,244);assert(screen==Networks);
    tapAt(130,120);assert(screen==Pass);
    tapAt(720,440);assert(screen==Pass);
    for(int i=0;i<8;i++)tapAt(55+i*76,170);
    capture();
    tapAt(720,440);assert(screen==Wifi && !net::persisted);
    for(char c:keys.value)assert(c==0);
    tapAt(100,340);assert(screen==Wifi && !net::persisted);
    f.state=net::Online;f.canSave=true;
    std::strcpy(f.ip,"192.168.1.123");
    std::strcpy(f.message,"Connected. Save this network?");
    draw();capture();
    tapAt(100,340);assert(screen==Save && !net::persisted);
    tapAt(530,351);assert(net::persisted);
    f.canSave=false;std::strcpy(f.saved,"Home Wi-Fi");
    draw();assert(screen==Location);
    tapAt(740,33);assert(screen==Options);
    tapAt(710,40);assert(screen==Home);
    assert(!ui.data.weatherTime && ui.radar.f.snapshot && !ui.radar.f.count);
    tapAt(65,26);assert(screen==About);draw();
    tapAt(684,450);assert(screen==About && updates::state==updates::Pending);
    updates::request(false);assert(updates::state==updates::Pending);
    updates::state=updates::Idle;
    updates::request(false);assert(updates::state==updates::Offline);
    assert(updates::compare("1.0.0-rc.9","1.0.0-rc.10\n")==updates::Newer);
    assert(updates::compare("1.0.0-rc.22","1.0.0")==updates::Newer);
    assert(updates::compare("1.0.0","1.0.0-rc.22")==updates::Ahead);
    assert(updates::compare("1.0.0","1.0.0\r\n")==updates::Current);
    for(auto bad:{"","404","<html>","1.0.0-rc.0","1.0.0-rc.1000","1.0.0\nextra","01.0.0"})
        assert(updates::compare("1.0.0",bad)==updates::Failed);
    updates::state=updates::Idle;
    tapAt(400,200);assert(screen==Home && ui.page==skydar::Radar);
    tapAt(490,325);assert(ui.page==skydar::Radar);
    assert(frame_interval_us()==25000 && sky::sweep(1)>0 && sky::sweep(10000)==0);
    tapAt(600,298);assert(ui.page==skydar::Radar);
    tapAt(665,392);assert(ui.page==skydar::Weather);
    tapAt(45,440);assert(ui.page==skydar::Radar);
    tapAt(706,445);assert(ui.page==skydar::Weather);
    tapAt(45,440);assert(ui.page==skydar::Radar);
    auto& m=live::mock;
    m.data=skydar::sample;
    m.fetched=m.data.weatherTime=m.data.airTime=std::time(nullptr);
    m.tracks.rangeNm=100;
    m.tracks.snapshotAge=0;
    m.lat=37.63910; m.lon=-120.99688;
    draw();assert(valley::layer.mask && valley::layer.count>=2);
    tapAt(413,445);assert(screen==Legend && frame_interval_us()==150000);
    tapAt(125,270);assert(screen==Home && ui.page==skydar::Radar);
    tapAt(315,25);assert(showMap);
    tapAt(61,444);assert(!showMap);
    tapAt(61,444);assert(showMap);
    for(int range:{25,50,100}) {
        skydar::Frame check{};
        check.rangeNm=range;
        for(int i:{0,1}) {
            const auto& city=valley::places[i];
            valley::Center center{city.lat,city.lon};
            const auto& other=valley::places[1-i];
            auto pt=center.project(other.lat,other.lon,range);
            check.count=0;
            assert(skydar::add(check,city.lat,city.lon,other.lat,other.lon,0,0,"MAP",1000));
            assert(check.targets[0].x==pt.x && check.targets[0].y==pt.y);
            std::memset(image,0,sizeof image);
            assert(valley::layer.paint(testCanvas,center,range));
            for(int y=0;y<480;y++) for(int x=0;x<800;x++)
                assert(!image[y*800+x] || valley::inside(x,y,210));
        }
    }
    for(auto center:{valley::Center{40.7128,-74.006},valley::Center{51.5074,-0.1278}}) {
        assert(valley::layer.prepare(center,25) && valley::layer.count>0);
        std::memset(image,0,sizeof image);
        assert(valley::layer.paint(testCanvas,center,25));
        for(int i=0;i<800*480;i++) assert(image[i]!=testCanvas.ink(0x287eaf));
    }
    for(const auto& city:valley::cities) {
        valley::Center c{city.lat*.0001,city.lon*.0001};
        if(!c.covered()) assert(valley::layer.prepare(c,25));
    }
    m.lat=m.lon=0;
    assert(!valley::layer.paint(testCanvas,{0,0},25));
    draw();tapAt(61,444);assert(showMap);
    assert(skydar::add(m.tracks,0,0,0,0.6,45,1,"TEST",2000,"abc123"));
    draw(); assert(ui.radar.f.count==0);
    tapAt(530,345);assert(!ui.radar.f.count && !ui.radar.f.demo);
    tapAt(640,345);assert(ui.radar.f.count==1);
    assert(ui.page==skydar::Radar && screen==Home);
    tapAt(565,417);assert(screen==Traffic);
    tapAt(250,120);assert(screen==Home && ui.page==skydar::Radar && !std::strcmp(ui.radar.key,"abc123"));
    release_touch(400,200,200,200);draw();assert(screen==Traffic);
    release_touch(400,200,200,200);draw();assert(screen==Home && ui.page==skydar::Weather);
    release_touch(200,200,400,200);draw();assert(screen==Traffic);
    tapAt(52,26);assert(screen==Home && ui.page==skydar::Radar);
    tapAt(515,70);assert(screen==Spotlight);
    tapAt(680,30);assert(screen==Spotlight);
    m.fetched-=301;draw();assert(screen==Spotlight && !ui.radar.key[0]);
    m.fetched+=301;draw();assert(!ui.radar.key[0]);
    std::strcpy(ui.radar.key,"abc123");draw();
    tapAt(72,30);assert(screen==Home);
    assert(!std::strcmp(spotlight::category("A7"),"Rotorcraft"));
    assert(!std::strcmp(spotlight::category(""),"Unknown"));
    // A missing ADS-B category must not block local specifications.
    std::strcpy(m.tracks.targets[0].typeCode,"C17");
    m.tracks.targets[0].military=true;
    draw();tapAt(515,70);assert(screen==Spotlight);
    tapAt(699,32);assert(screen==Specs && reference==specs::find("C17"));
    assert(!std::strcmp(reference->weight,"585,000 lb"));
    tapAt(72,30);assert(screen==Home);
    m.tracks.targets[0].typeCode[0]=0;
    m.tracks.targets[0].military=false;
    auto original=m.tracks;
    for(int i=0;i<31;i++) {
        char id[12];
        std::snprintf(id,sizeof id,"A%02d",i);
        assert(skydar::add(m.tracks,0,0,0,0.01*(1+i),45,2,id,1000,id,0,"C172"));
    }
    draw();tapAt(565,417);assert(trafficPage==5 && screen==Traffic);
    tapAt(82,440);assert(trafficPage==4);
    tapAt(722,440);assert(trafficPage==5);
    tapAt(125,380);assert(screen==Traffic);
    tapAt(125,115);assert(screen==Home && !std::strcmp(ui.radar.key,"A30"));
    tapAt(742,70);assert(screen==Spotlight);
    tapAt(699,32);assert(screen==Specs && !std::strcmp(reference->code,"C172"));
    tapAt(72,30);assert(screen==Home && ui.page==skydar::Radar);
    for(const auto& model:specs::models) {
        assert(specs::find(model.code)==&model);
        assert(!model.note || Canvas::width(model.note,16)<=756);
        assert(airframe::shape(model.code)!=airframe::Generic);
        assert(Canvas::width(model.capacityLabel,16)<170);
        assert(Canvas::width(model.rangeLabel,16)<170);
        assert(Canvas::width(model.name,16)<198 && Canvas::width(model.engineFamily,18)<=470);
        assert(std::strstr(model.length," ft") && std::strstr(model.span," ft"));
        assert(std::strstr(model.range," mi") && std::strstr(model.weight," lb"));
        Canvas c{image};
        specs::draw(c,model);
    }
    assert(!specs::find("") && !specs::find("ZZZZ"));
    tapAt(565,417);m.tracks={};draw();assert(trafficPage==0 && screen==Traffic);
    tapAt(125,115);assert(screen==Traffic);
    m.tracks=original;
    release_touch(150,230,360,230);draw();assert(screen==Home && ui.page==skydar::Radar);
    tapAt(706,420);assert(ui.page==skydar::Weather);
    tapAt(510,439);tapAt(710,439);tapAt(110,439);
    refreshData(m.fetched+301);assert(!ui.radar.f.count);
    refreshData(m.fetched+3601);assert(!ui.data.weatherTime && ui.data.airTime);
    refreshData(m.fetched+10801);assert(!ui.data.airTime);
    tapAt(765,33);assert(screen==Menu);capture();
    tapAt(160,430);assert(screen==Sources && personal && live::activePersonal);
    tapAt(400,122);assert(screen==Menu && !personal && !live::activePersonal && !m.tracks.count);
    tapAt(160,430);assert(screen==Sources && !personal);
    tapAt(400,238);assert(screen==Menu && personal && live::activePersonal && !m.tracks.count);
    tapAt(160,430);tapAt(400,122);assert(screen==Menu && !personal);
    tapAt(300,273);assert(screen==Options);
    assert(prefs::pwm==75);
    auto day=image[0];
    tapAt(410,160);assert(edit.night && !pref.night && prefs::pwm==12 && image[0]!=day);
    tapAt(50,30);assert(screen==Menu && prefs::pwm==75);
    tapAt(300,273);tapAt(410,160);tapAt(700,30);
    assert(screen==Home && prefs::pwm==75);
    tapAt(765,33);tapAt(300,273);tapAt(410,160);tapAt(250,105);
    assert(prefs::pwm==5);
    tapAt(410,260);
    tapAt(410,320);tapAt(410,375);tapAt(405,210);tapAt(611,435);
    refreshData(m.fetched);
    assert(pref.celsius && pref.metricWind && pref.timeout==30 && ui.data.temp==17);
    assert(prefs::current.night && prefs::pwm==5 && ui.radar.f.rangeNm==50);
    ms+=31000;draw();assert(asleep && prefs::pwm==0);
    tapAt(283,122);assert(screen==Menu && !asleep && prefs::pwm==5);
    tapAt(300,123);assert(screen==Wifi);
    tapAt(650,355);assert(screen==Forget && net::persisted);
    tapAt(600,355);assert(!net::persisted && !personal);
    go(Menu);tapAt(300,205);assert(screen==Locate);
    tapAt(320,240);assert(screen==Home && !std::strcmp(prefs::current.location,live::autoLocation));
    go(Menu);tapAt(300,205);tapAt(320,120);assert(screen==Location && !*keys.value);
    go(Menu);tapAt(300,350);assert(screen==Reset);
    tapAt(600,355);assert(screen==Wifi && personal && live::activePersonal);
}

