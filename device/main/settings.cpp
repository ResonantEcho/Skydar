#include "spotlight.h"
#include "sweep.h"
#include "legend.h"
#include "traffic_board.h"
#include "feeds.h"
#include <ctime>
#include "keyboard.h"
#include "splash.h"
#include "wifi.h"
#include "preferences.h"
#include "station.h"
#include "visuals.h"
#include "lv_controls.h"
#include "radar_stats.h"

namespace {
using namespace sky;
enum Screen { Home, Traffic, Legend, Spotlight, Specs, Sources, About, Menu, Wifi, Networks, Name, Pass, Location, Locate, Options, Forget, Reset, Save };
Screen screen=Home;
bool personal=live::defaultPersonal;
skydar::Station ui;
Keyboard keys;
prefs::Values pref,edit;
net::Status radio;
char target[33]{};
int page=0,trafficPage=0;
unsigned last=0,now=0;
bool asleep=false,ready=false;
bool setup=false,waitingSave=false;
void nextSetup();
const char *note="";

const prefs::Values& displayValues() { return screen==Options ? edit : pref; }
int brightness() {
    const auto& v=displayValues();
    return v.night ? std::max(5,v.brightness/6) : v.brightness;
}
void light() {
    if(ready) prefs::backlight(asleep?0:brightness());
}
void apply() {
    ui.radar.f.rangeNm=pref.range;
    light();
}
live::Snapshot feed;
bool showMap=true;
void refreshData(int64_t clock) {
    live::read(feed);
    ui.data=feed.data;
    auto& f=ui.radar.f;
    f.snapshot=true;
    f.count=0;
    f.snapshotAge=-1;
    int64_t age=clock-feed.fetched;
    if(feed.fetched && age>=0 && age+feed.tracks.snapshotAge<=300) {
        f.snapshotAge=int(age)+feed.tracks.snapshotAge;
        for(int i=0;i<feed.tracks.count;i++) {
            auto t=feed.tracks.targets[i];
            if(t.distanceNm>f.rangeNm || t.ageSec+age>300) continue;
            t.x=240+std::lround((t.x-240)*100/f.rangeNm);
            t.y=240+std::lround((t.y-240)*100/f.rangeNm);
            t.ageSec+=age;
            f.targets[f.count++]=t;
        }
    }
    if(skydar::hdSelected(f,ui.radar.key)<0) ui.radar.key[0]=0;
    ui.now=clock;
    ui.online=true;
    if(clock-ui.data.weatherTime>3600 || clock<ui.data.weatherTime-300) ui.data.weatherTime=0;
    if(clock-ui.data.airTime>10800 || clock<ui.data.airTime-300) ui.data.airTime=0;
    auto& a=ui.data;
    auto toC=[](int v){return int(std::lround((v-32)*5.0/9));};
    if(pref.celsius) {
        a.temp=toC(a.temp); a.feels=toC(a.feels);
        for(auto& d:a.days){ d.low=toC(d.low); d.high=toC(d.high); }
    }
    if(pref.metricWind) a.wind=int(std::lround(a.wind*1.609344));
}
void go(Screen s) { keys.clear(); screen=s; note=""; light(); }
void networks() {
    go(Networks); page=0;
    if(!net::scan()) note="Scan busy. Try again.";
}
void nextSetup(){
    if(setup && !*pref.location) {
        go(Location);
        keys.begin("Optional city, ZIP or coordinates","",64,false);
    } else go(Home);
}
void password() {
    go(Pass);
    char title[64];
    std::snprintf(title,sizeof title,"Password for %s",target);
    keys.begin(title,"",63,true);
}
bool busy() {return radio.state==net::Joining || radio.state==net::Scanning;}
void action(bool ok){ if(!ok) note="Busy. Try again."; }

void keyTap(int x,int y) {
    int result=keys.tap(x,y);
    if(!result) return;
    if(result<0){
        if(screen==Location && setup){edit=pref;go(Options);}
        else go(screen==Location?Menu:Networks);
        return;
    }
    if(screen==Location) {
        if(!std::strcmp(keys.value,live::autoLocation) || !prefs::validLocation(keys.value)) {note="Enter a city, ZIP or latitude,longitude";return;}
        auto temp=pref;
        std::snprintf(temp.location,sizeof temp.location,"%s",keys.value);
        if(!prefs::save(temp)){note="Could not save"; return;}
        pref=temp; live::change(pref.location);
        if(setup){edit=pref;go(Options);return;}
        go(Menu); note="Location saved";
    } else if(screen==Name) {
        size_t n=std::strlen(keys.value);
        if(!n || n>32) {note="Enter a network name";return;}
        std::memcpy(target,keys.value,n+1);
        password();
    } else {
        if(std::strlen(keys.value)<8) {note="Enter at least 8 characters";return;}
        if(!net::join(target,keys.value)){note="Busy. Try again.";return;}
        go(Wifi);
    }
}
void button(Canvas& c,int x,int y,int w,const char* label,bool on=false) {
    c.round(x,y,w,50,13,on?aqua:0x203754);
    c.center(x+w/2,y+16,label,16,on?bg:ice);
}
void gear(Canvas& c) {
    c.round(744,3,50,39,12,0x213852);
    for(int k=0;k<8;k++){
        float a=k*0.78539816f;
        c.disk(769+int(12*std::sin(a)),22+int(12*std::cos(a)),3,ice);
    }
    c.disk(769,22,12,ice); c.disk(769,22,6,0x213852);
}
void header(Canvas& c,const char* title) {
    c.box(0,0,800,480,bg);
    button(c,20,14,96,"Back");
    c.text(138,24,title,24,ice);
    button(c,658,14,122,"Radar");
    if(*note) c.center(400,69,note,16,gold);
}
// Each back buffer retains a fully rendered menu. Never retain keyboard data.
struct MenuState {
    uint16_t* pixels=nullptr;
    bool night=false,source=false;
    char address[16]{},location[65]{},message[80]{};
    bool unchanged(Canvas& c) {
        const char* ip=radio.state==net::Online?radio.ip:"";
        if(pixels==c.pixels && night==c.night && source==personal &&
           !std::strcmp(ip,address) && !std::strcmp(location,pref.location) &&
           !std::strcmp(message,note)) return true;
        pixels=c.pixels;
        night=c.night;
        source=personal;
        std::snprintf(address,sizeof address,"%s",ip);
        std::snprintf(location,sizeof location,"%s",pref.location);
        std::snprintf(message,sizeof message,"%s",note);
        return false;
    }
};
MenuState menus[2];
void drawSettings(Canvas& c) {
    char buf[100];
    if(screen==Name || screen==Pass || screen==Location) {
        keys.draw(c);
        if(*note){c.round(175,126,450,25,8,0x572739); c.center(400,129,note,16,ice);}
        return;
    }
    if(screen==Locate) {
        header(c,"Radar center");
        button(c,24,102,752,"Manual   /   City, ZIP or coordinates",std::strcmp(pref.location,live::autoLocation)!=0);
        c.text(36,166,"Best for a fixed location. Coordinates give the most precise center.",16,muted);
        button(c,24,217,752,"Use approximate IP location",!std::strcmp(pref.location,live::autoLocation));
        c.text(36,284,"Replaces the saved center for radar and weather.",18,gold);
        c.text(36,325,"ipwho.is estimates your location from your public IP on startup",16,ice);
        c.text(36,352,"and Wi-Fi network changes. Wi-Fi names and passwords stay local.",16,ice);
        c.text(36,405,"Cellular networks and VPNs may place you in another city.",16,gold);
        return;
    }
    if(screen==Menu) {
        header(c,"Settings");
        const char* labels[]={"Wi-Fi","Location","Display and units","System reset"};
        const char* values[]={radio.state==net::Online?radio.ip:"Network setup",*pref.location?pref.location:"City, ZIP or coordinates","Range, brightness, timeout","Clear network and settings"};
#ifdef SKYDAR_LVGL
        if(!lvmenu::rows.draw(c,labels,values))
#endif
        for(int i=0;i<4;i++) {
            int y=98+i*76;
            c.round(20,y,760,66,15,0x122940);
            c.text(43,y+19,labels[i],24,i==3?coral:ice);
            std::snprintf(buf,sizeof buf,"%.27s",values[i]);
            c.text(327,y+23,buf,16,muted);
            c.text(737,y+19,">",24,aqua);
        }
        button(c,20,407,310,"Aircraft data source",true);
        c.text(350,425,personal?"adsb.fi   /   15 seconds":"ADSB.lol   /   Standard",16,ice);
    } else if(screen==Sources) {
        header(c,"Aircraft data source");
        button(c,24,100,750,"Standard   /   ADSB.lol   /   3 minutes",!personal);
        c.text(36,167,"Until restart. Uses a shared daily allowance per public IP.",16,muted);
        button(c,24,215,750,"adsb.fi   /   15 seconds   (default)",personal);
        c.text(36,281,"Noncommercial use only. Higher data usage.",18,gold);
        c.text(36,320,"Your rounded location is sent to https://adsb.fi/",16,ice);
        c.text(36,350,"Restart restores adsb.fi. Weather stays on Open-Meteo.",16,ice);
        c.text(36,416,"Open-Meteo   /   CAMS   /   GeoNames",16,muted);
    } else if(screen==Networks) {
        header(c,"Choose Wi-Fi");
        button(c,510,14,123,"Rescan");
        if(!*note) c.center(400,69,busy()?"Scanning...":"2.4 GHz   /   WPA2 or WPA3 (password)",16,muted);
        for(int i=0;i<5 && page*5+i<radio.count;i++) {
            const auto& ap=radio.aps[page*5+i];
            int y=100+i*60;
            c.round(20,y,760,54,12,0x122940);
            c.text(42,y+17,ap.ssid,16,ap.supported?ice:muted);
            std::snprintf(buf,sizeof buf,"%d dBm",ap.rssi);
            c.text(625,y+17,ap.supported?buf:"Unsupported",16,ap.supported?aqua:gold);
            if(ap.supported) c.text(742,y+13,">",24,aqua);
        }
        if(!radio.count && !busy()) c.center(400,215,*radio.message?radio.message:"No networks found",16,gold);
        button(c,20,415,225,"Enter SSID manually",true);
        if(page) button(c,470,415,140,"Previous");
        if((page+1)*5<radio.count) button(c,625,415,155,"Next");
    } else if(screen==Wifi) {
        header(c,"Wi-Fi");
        c.gradient(20,97,760,165,20,0x164269,0x122940);
        c.text(46,117,radio.state==net::Online?"Connected":radio.state==net::Joining?"Connecting...":"Network status",24,ice);
        c.text(46,161,radio.ssid,16,aqua);
        c.text(46,195,radio.message,16,ice);
        c.text(46,226,radio.ip,16,muted);
        std::snprintf(buf,sizeof buf,"Saved network    %s",*radio.saved?radio.saved:"None");
        c.text(30,280,buf,16,muted);
        if(radio.canSave) {
            button(c,20,332,222,"Save network",true);
            button(c,256,332,222,"Use once");
        } else if(*radio.saved && !busy()) button(c,20,332,222,"Reconnect");
        if(*radio.saved && !busy()) button(c,552,332,228,"Forget saved network");
        if(!busy()) button(c,20,411,315,"Choose a network",true);
        if(radio.state==net::Failed && *target) button(c,352,411,225,"Retry password");
    } else if(screen==Options) {
        header(c,"Display and units");
        const char* fields[]={"Brightness","Night mode","Sleep after","Radar range","Temperature","Wind"};
        const char* options[][4]={{"25%","50%","75%","100%"},{"Off","On"},{"Never","30 sec","1 min","5 min"},{"28.8 mi","57.5 mi","115.1 mi"},{"F","C"},{"mph","km/h"}};
        int active[]={edit.brightness/25-1,edit.night,edit.timeout==300?3:edit.timeout/30,edit.range==100?2:edit.range/25-1,edit.celsius,edit.metricWind};
        for(int i=0;i<6;i++){
            int y=88+i*54;
            c.text(26,y+16,fields[i],16,ice);
            for(int j=0;j<4 && options[i][j];j++) button(c,216+j*142,y,134,options[i][j],active[i]==j);
        }
        char preview[64];
        std::snprintf(preview,sizeof preview,"%s preview   /   %d%% backlight",edit.night?"Night":"Day",brightness());
        c.text(26,433,preview,16,edit.night?gold:muted);
        button(c,545,418,230,"Save preferences",true);
    } else {
        bool save=screen==Save;
        header(c,save?"Save network":screen==Forget?"Forget network":"Reset Skydar");
        c.center(400,158,save?"Save this password on the display?":screen==Forget?"Remove the saved Wi-Fi network?":"Remove Wi-Fi and all preferences?",24,ice);
        c.center(400,216,save?"This test build stores credentials unencrypted in flash.":"This clears your settings. It does not reinstall the factory demo.",16,gold);
        c.center(400,247,save?"Anyone with physical access could read them. Use once avoids saving.":"",16,muted);
        button(c,135,331,242,save?"Use once":"Cancel");
        button(c,420,331,242,save?"Save on device":"Confirm removal",true);
    }
}

bool inside(int x,int y,int left,int top,int w,int h=50){
    return x>=left && x<left+w && y>=top && y<top+h;
}
void tap(int x,int y) {
    note="";
    if(screen==Name || screen==Pass || screen==Location){keyTap(x,y);return;}
    if(inside(x,y,658,14,122)) {ui.page=skydar::Radar;setup=false;waitingSave=false;go(Home);return;}
    if(inside(x,y,20,14,96)) {
        if(screen==Wifi || screen==Options){setup=false;waitingSave=false;}
        go(screen==Menu?Home:(screen==Networks || screen==Save || screen==Forget)?Wifi:Menu);
        return;
    }
    if(screen==Menu) {
        if(inside(x,y,20,98,760,66)) go(Wifi);
        if(inside(x,y,20,174,760,66)) go(Locate);
        if(inside(x,y,20,250,760,66)) {edit=pref;go(Options);}
        if(inside(x,y,20,326,760,66)) go(Reset);
        if(inside(x,y,20,407,310)) go(Sources);
    } else if(screen==Locate) {
        if(inside(x,y,24,102,752)) {
            go(Location);
            keys.begin("City, ZIP or latitude,longitude",std::strcmp(pref.location,live::autoLocation)?pref.location:"",64,false);
        } else if(inside(x,y,24,217,752)) {
            auto temp=pref;
            std::strcpy(temp.location,live::autoLocation);
            if(!prefs::save(temp)){note="Could not save";return;}
            pref=temp;
            live::change(pref.location);
            ui.page=skydar::Radar;
            go(Home);
        }
    } else if(screen==Sources) {
        if(inside(x,y,24,100,750) || inside(x,y,24,215,750)) {
            personal=y>=215;
            live::selectSource(personal);
            go(Menu);
        }
    } else if(screen==Networks) {
        if(inside(x,y,510,14,123) && !busy()) networks();
        if(inside(x,y,470,415,140) && page>0) page--;
        if(inside(x,y,625,415,155) && (page+1)*5<radio.count) page++;
        if(inside(x,y,20,415,225)){go(Name);keys.begin("Network name","",32,false);return;}
        if(!busy()) for(int i=0;i<5 && page*5+i<radio.count;i++) {
            auto& ap=radio.aps[page*5+i];
            if(!inside(x,y,20,100+i*60,760,54)) continue;
            if(!ap.supported) {note="Choose WPA2 or WPA3 (password)";return;}
            std::memcpy(target,ap.ssid,sizeof target);
            password(); return;
        }
    } else if(screen==Wifi && !busy()) {
        if(inside(x,y,20,411,315)) networks();
        else if(inside(x,y,352,411,225) && radio.state==net::Failed && *target) password();
        else if(inside(x,y,20,332,222)) {
            if(radio.canSave) go(Save);
            else if(*radio.saved) action(net::reconnect());
        } else if(radio.canSave && inside(x,y,256,332,222)) nextSetup();
        else if(*radio.saved && inside(x,y,552,332,228)) go(Forget);
    } else if(screen==Options) {
        if(inside(x,y,545,418,230)) {
            if(!prefs::save(edit)) {note="Could not save preferences";return;}
            pref=edit; apply(); if(setup){setup=false;go(Home);return;} go(Menu); note="Preferences saved"; return;
        }
        if(x<216 || x>=784 || y<88 || y>=412 || (x-216)%142>=134 || (y-88)%54>=50) return;
        int i=(y-88)/54,j=(x-216)/142;
        constexpr int times[]={0,30,60,300};
        if(i==0) edit.brightness=(j+1)*25;
        if(i==1 && j<2) edit.night=j;
        if(i<2) light();
        if(i==2) edit.timeout=times[j];
        if(i==3 && j<3) edit.range=25<<j;
        if(i==4 && j<2) edit.celsius=j;
        if(i==5 && j<2) edit.metricWind=j;
    } else if(screen==Save || screen==Reset || screen==Forget) {
        if(inside(x,y,135,331,242)) {if(screen==Save) nextSetup(); else go(screen==Reset?Menu:Wifi);return;}
        if(!inside(x,y,420,331,242)) return;
        if(screen==Save) {go(Wifi);waitingSave=net::save();action(waitingSave);return;}
        if(!net::forget()) {note="Wi-Fi busy. Try again.";return;}
        if(screen==Reset) {
            if(!prefs::reset()) {note="Could not clear preferences";return;}
            pref={};apply();live::change("");personal=live::defaultPersonal;live::selectSource(personal);
        }
        target[0]=0;go(Wifi);
    }
}
const specs::Model* reference=nullptr;
bool first=true,showIntro=true;
}

extern "C" void device_init(){
    pref=prefs::load();apply();
    screen=Wifi;
    net::start();
    live::start(pref.location);
    ui.data={}; ui.radar.key[0]=0;
}
extern "C" void display_ready(){ready=true;light();}
extern "C" void release_touch(int x,int y,int u,int v) {
    if(showIntro) return;
    first=false;
    last=now;
    if(asleep){asleep=false;light();return;}
    bool click=std::abs(x-u)<=14 && std::abs(y-v)<=14;
    int dx=u-x;
    bool swipe=std::abs(dx)>=64 && std::abs(dx)>2*std::abs(v-y);
    if(screen==About && click && inside(u,v,582,431,204,44)) {
        updates::request(radio.state==net::Online);
        return;
    }
    if(screen==About || screen==Legend) {
        if(click || swipe) go(Home);
    } else if(screen==Spotlight) {
        if(swipe || (click && inside(u,v,14,12,124,48))) go(Home);
        else if(click && inside(u,v,611,12,174,48)) {
            reference=specs::selected(ui.radar);
            if(reference) go(Specs);
        }
    } else if(screen==Specs) {
        if(swipe || (click && inside(u,v,16,12,122))) go(Home);
    } else if(screen==Traffic) {
        if(swipe || (click && inside(u,v,12,7,112,48))) {
            ui.page=swipe && dx<0?skydar::Weather:skydar::Radar;
            go(Home);
        } else if(click) {
            auto& f=ui.radar.f;
            if(inside(u,v,12,422,148) && trafficPage>0) --trafficPage;
            if(inside(u,v,640,422,148) && trafficPage<board::lastPage(f.count)) ++trafficPage;
            if(inside(u,v,10,board::top,780,board::rows*board::height)) {
                int i=trafficPage*board::rows+(v-board::top)/board::height;
                if(i<f.count) {
                    std::memcpy(ui.radar.key,f.targets[i].identity,sizeof ui.radar.key);
                    ui.page=skydar::Radar;
                    go(Home);
                }
            }
        }
    } else if(screen==Home) {
        if(click && inside(u,v,0,0,164,ui.page==skydar::Radar?42:65)) go(About);
        else if(click && ui.page==skydar::Radar && inside(u,v,mapX,mapY,mapW,mapH) &&
                valley::layer.prepare({feed.lat,feed.lon},ui.radar.f.rangeNm)) showMap=!showMap;
        else if(click && ui.page==skydar::Radar && inside(u,v,364,422,104,45)) go(Legend);
        else if(click && ui.page==skydar::Radar && inside(u,v,498,44,285,51)) {
            if(skydar::hdSelected(ui.radar.f,ui.radar.key)>=0) go(Spotlight);
        } else if((ui.page==skydar::Radar && ((click && inside(u,v,trafficX,weatherY,navW,navH)) || (swipe && dx<0))) ||
           (ui.page==skydar::Weather && swipe && dx>0)) {
            int selected=skydar::hdSelected(ui.radar.f,ui.radar.key);
            trafficPage=selected<0?0:selected/board::rows;
            go(Traffic);
        } else if(click && u>=737 && v<58) go(Menu);
        else if(!click || !sky::radarControls(ui,u,v)) ui.release(x,y,u,v);
    } else if(click) tap(u,v);
}
extern "C" unsigned frame_interval_us() {
    return screen==Home && ui.page==skydar::Radar && !asleep && !showIntro ? 25000u : 150000u;
}
extern "C" void radar_sample(bool radar,unsigned start,unsigned end,unsigned repeated,unsigned errors,bool separate) {
    timing::meter.separate=separate;
    timing::meter.sample(radar,start,end,repeated,errors,feed.fetched);
}
extern "C" void render_frame(uint16_t* pixels,unsigned ms){
    now=ms;
    Canvas c{pixels,displayValues().night};
    auto& cache=motion::frame(pixels);
    auto& menu=menus[motion::slot(pixels)];
    if(cache.buffer!=pixels) cache.sweep.ready=false;
    cache.buffer=pixels;
    if(showIntro || screen!=Menu) menu.pixels=nullptr;
    if(showIntro || screen!=Home || ui.page!=skydar::Radar) cache.sweep.ready=false;
    if(screen==Legend) {legend::draw(c);return;}
    if(showIntro && ms<intro::duration) {intro::draw(c,ms); return;}
    showIntro=false;
    net::read(radio);
    if(first && (*radio.saved || radio.state==net::Scanning || radio.state==net::Unavailable ||
        *radio.message)) {
        first=false;
        if(*radio.saved) go(Home);
        else if(radio.state!=net::Unavailable) {setup=true;go(Networks);}
    }
    if(waitingSave && screen==Wifi && !radio.canSave) {
        waitingSave=false;
        if(radio.state==net::Online && !std::strcmp(target,radio.saved)) nextSetup();
    }
    if(pref.timeout && now-last>=unsigned(pref.timeout)*1000 && !asleep) {
        asleep=true;light();
        if(screen==Pass)go(Wifi);
    }
    if(screen==About) {intro::draw(c,ms%intro::duration,true);timing::meter.draw(c);return;}
    if(screen==Specs && reference) {specs::draw(c,*reference);return;}
    if(screen==Spotlight) {
        refreshData(std::time(nullptr));
        spotlight::draw(c,ui.radar,personal?"adsb.fi":"ADSB.lol / ODbL",radio.state==net::Online);
        return;
    }
    if(screen==Home || screen==Traffic) {
        refreshData(std::time(nullptr));
        const char* problem=!*pref.location?"Set location in Settings":
            radio.state!=net::Online?"Wi-Fi offline":feed.status;
        if(screen==Traffic) {
            trafficPage=std::min(trafficPage,board::lastPage(ui.radar.f.count));
            board::draw(c,ui.radar,trafficPage,problem?problem:feed.traffic,radio.state==net::Online,personal);
            return;
        }
        auto stamp=ui.page==skydar::Air?ui.data.airTime:ui.data.weatherTime;
        const char* status=nullptr;
        if(ui.page==skydar::Radar) {
            if(!ui.radar.f.count) status=problem?problem:feed.traffic;
        } else if(!stamp) status=problem?problem:"Waiting for fresh data";
        int selected=ui.page==skydar::Radar?skydar::hdSelected(ui.radar.f,ui.radar.key):-1;
        valley::Center center{feed.lat,feed.lon};
        if(ui.page==skydar::Radar && cache.reuse(c,ui.radar.f,selected,
            ui.data.weatherTime?ui.data.temp:-999,feed.lat,feed.lon,radio.state==net::Online,
            personal,showMap,pref.celsius,status)) {
            timing::meter.path=timing::Sweep;
            if(cache.agesChanged) {
                sky::ageBadge(c,ui.radar.f);
                sky::positionAge(c,ui.radar.f,selected);
            }
            cache.sweep.paint(c,sky::sweep(ms));
            return;
        }
        const char* name=selected<0?nullptr:specs::nameFor(ui.radar.f.targets[selected].typeCode);
        if(ui.page==skydar::Radar) {
            timing::meter.path=cache.partial?timing::Update:timing::Full;
            sky::radar(c,ui.radar,-1.f,ui.data.weatherTime?ui.data.temp:-999,
                       pref.celsius,status,name,personal,showMap?&center:nullptr,
                       cache.overlay.valid?&cache.overlay:nullptr,cache.partial,cache.cards);
        } else sky::draw(c,ui,-1.f,pref.celsius,pref.metricWind,status,asleep?0:ms,name,personal,showMap?&center:nullptr);
        if(ui.page==skydar::Radar && !std::strcmp(pref.location,live::autoLocation)) {
            char estimate[48];
            std::snprintf(estimate,sizeof estimate,"%s",*feed.city?feed.city:"IP estimate");
            while(*estimate && Canvas::width(estimate,16)>152) estimate[std::strlen(estimate)-1]=0;
            c.text(780-Canvas::width(estimate,16),297,estimate,16,gold);
        }
        if(ui.page==skydar::Radar && valley::layer.prepare(center,ui.radar.f.rangeNm)) {
            if(showMap) sky::mapControl(c,mapX,mapY,mapW,mapH);
            else glass(c,mapX,mapY,mapW,mapH,12,0x41516a,0x203044,0x172434);
            c.disk(mapX+15,mapY+22,4,showMap?aqua:muted);
            c.center(mapX+59,mapY+13,showMap?"Map on":"Map off",16,showMap?ice:muted);
        }
        if(ui.page==skydar::Radar) {
            cache.sweep.paint(c,sky::sweep(ms));
            c.box(674,8,114,34,0x19283b);
            c.disk(683,26,5,radio.state==net::Online?aqua:muted);
            c.text(693,17,"Wi-Fi",16,ice);
        } else {
            char label[80];
            std::snprintf(label,sizeof label,"%s",feed.city);
            while(*label && c.width(label,16)>367) label[std::strlen(label)-1]=0;
            c.text(359,10,label,16,aqua);
            if(stamp) {
                int mins=ui.now>stamp?int((ui.now-stamp)/60):0;
                std::snprintf(label,sizeof label,"%s%d min ago  /  Open-Meteo%s",
                    problem?"Offline  /  ":"Updated ",mins,ui.page==skydar::Air?" + CAMS":"");
                c.text(359,36,label,16,muted);
            }
        }
        gear(c);
        c.overlay=nullptr;
    } else if(screen!=Menu || !menu.unchanged(c)) drawSettings(c);
}

