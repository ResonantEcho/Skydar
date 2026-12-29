// Run the device UI against fake network and preference providers.
#include "../device/main/settings.cpp"
#include <cassert>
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
    auto& f=net::fake;
    f.count=4;
    f.aps[0]={"Home Wi-Fi",-42,true};
    f.aps[1]={"Workshop",-59,true};
    f.aps[2]={"Guest",-71,false};
    f.aps[3]={"Office",-78,true};
    std::strcpy(f.message,"Choose a network");
    device_init();display_ready();draw();
    assert(showIntro);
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
    tapAt(765,33);assert(screen==Menu);capture();
    tapAt(300,273);assert(screen==Options);
    tapAt(410,320);tapAt(410,375);tapAt(405,210);tapAt(611,435);
    assert(pref.celsius && pref.metricWind && pref.timeout==30 && ui.data.temp==17);
    ms+=31000;draw();assert(asleep && prefs::pwm==0);
    tapAt(283,122);assert(screen==Menu && !asleep);
    tapAt(300,123);assert(screen==Wifi);
    tapAt(650,355);assert(screen==Forget && net::persisted);
    tapAt(600,355);assert(!net::persisted);
}
