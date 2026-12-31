// All radio and NVS work runs on the worker. Only non-secret status reaches the screen.
#include "wifi.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "nvs.h"

namespace net {
namespace {
struct Credentials { char ssid[33], pass[64]; };
enum Action { None, Scan, Join, Save, Forget, Reconnect };
SemaphoreHandle_t gate;
Status display{}, view{};
Action pending=None;
Credentials requested{}, candidate{}, saved{};
std::atomic<bool> hasIP{false};
esp_netif_t *iface;
nvs_handle_t store;
int64_t deadline=0, retry=0;
unsigned backoff=5;
bool testing=false;

template<class T> void clear(T& obj) {
    volatile unsigned char* p=reinterpret_cast<volatile unsigned char*>(&obj);
    for(size_t i=0;i<sizeof obj;i++) p[i]=0;
}

bool printable(const char* s,size_t min,size_t cap) {
    if (!s) return false;
    size_t n=strnlen(s,cap);
    if(n<min || n>=cap) return false;
    for(size_t i=0;i<n;i++) if(s[i]<32 || static_cast<unsigned char>(s[i])>126) return false;
    return true;
}

void publish(State state,const char* msg) {
    view.state=state;
    view.canSave=state==Online && testing;
    if(state!=Online) view.ip[0]=0;
    std::snprintf(view.message,sizeof view.message,"%s",msg);
    std::memcpy(view.saved,saved.ssid,sizeof view.saved);
    xSemaphoreTake(gate,portMAX_DELAY);
    display=view;
    xSemaphoreGive(gate);
}

void notify(void*,esp_event_base_t base,int32_t id,void*) {
    hasIP.store(base==IP_EVENT && id==IP_EVENT_STA_GOT_IP);
}

bool init() {
    if(nvs_flash_init()!=ESP_OK ||
       nvs_open("skydar_wifi",NVS_READWRITE,&store)!=ESP_OK ||
       esp_netif_init()!=ESP_OK) return false;
    auto err=esp_event_loop_create_default();
    if(err!=ESP_OK && err!=ESP_ERR_INVALID_STATE) return false;
    iface=esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable=false;
    return iface && esp_wifi_init(&cfg)==ESP_OK &&
        esp_wifi_set_storage(WIFI_STORAGE_RAM)==ESP_OK &&
        esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,notify,nullptr)==ESP_OK &&
        esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,notify,nullptr)==ESP_OK &&
        esp_event_handler_register(IP_EVENT,IP_EVENT_STA_LOST_IP,notify,nullptr)==ESP_OK &&
        esp_wifi_set_mode(WIFI_MODE_STA)==ESP_OK && esp_wifi_start()==ESP_OK;
}

bool online() {
    esp_netif_ip_info_t info{};
    wifi_ap_record_t ap{};
    if(!hasIP.load() || !view.ssid[0] || esp_wifi_sta_get_ap_info(&ap)!=ESP_OK ||
       std::strncmp(reinterpret_cast<const char*>(ap.ssid),view.ssid,sizeof view.ssid)!=0 ||
       esp_netif_get_ip_info(iface,&info)!=ESP_OK || !info.ip.addr) return false;
    std::snprintf(view.ip,sizeof view.ip,IPSTR,IP2STR(&info.ip));
    return true;
}

void offline(const char* msg) {
    esp_wifi_disconnect();
    hasIP=false;
    clear(candidate);
    testing=false;
    view.ssid[0]=0;
    if(saved.ssid[0]) {
        retry=esp_timer_get_time()+backoff*1000000LL;
        if(backoff<60) backoff=backoff>=30 ? 60 : backoff*2;
    }
    publish(Failed,msg);
}

void connect(const Credentials& cred,bool test) {
    retry=0;
    esp_wifi_disconnect();
    hasIP=false;
    testing=test;
    std::memcpy(view.ssid,cred.ssid,sizeof view.ssid);
    publish(Joining,"Connecting...");
    wifi_config_t config{};
    std::memcpy(config.sta.ssid,cred.ssid,std::strlen(cred.ssid));
    std::memcpy(config.sta.password,cred.pass,std::strlen(cred.pass));
    config.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    config.sta.pmf_cfg.capable=true;
    config.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
    auto rc=esp_wifi_set_config(WIFI_IF_STA,&config);
    clear(config);
    deadline=esp_timer_get_time()+18000000;
    if(rc!=ESP_OK || esp_wifi_connect()!=ESP_OK) offline("Could not start connection");
}

void discover() {
    publish(Scanning,"Scanning 2.4 GHz...");
    static wifi_ap_record_t records[48];
    uint16_t total=48;
    bool ok=esp_wifi_scan_start(nullptr,true)==ESP_OK &&
        esp_wifi_scan_get_ap_records(&total,records)==ESP_OK;
    if(!ok) esp_wifi_clear_ap_list();
    view.count=0;
    // IDF returns strongest signal first. Ignore duplicate names and hidden networks.
    for(unsigned i=0;ok && i<total && view.count<24;i++) {
        auto& ap=records[i];
        const char* name=reinterpret_cast<const char*>(ap.ssid);
        if(!printable(name,1,sizeof ap.ssid)) continue;
        bool supported=ap.authmode==WIFI_AUTH_WPA2_PSK ||
            ap.authmode==WIFI_AUTH_WPA_WPA2_PSK || ap.authmode==WIFI_AUTH_WPA3_PSK ||
            ap.authmode==WIFI_AUTH_WPA2_WPA3_PSK;
        int n=0;
        while(n<view.count && std::strcmp(view.aps[n].ssid,name)!=0) ++n;
        if(n<view.count && (view.aps[n].supported || !supported)) continue;
        if(n==view.count) ++view.count;
        auto& item=view.aps[n];
        std::strcpy(item.ssid,name);
        item.rssi=ap.rssi;
        item.supported=supported;
    }
    const char* msg=!ok?"Scan failed. Try again.":view.count?"Choose a network":"No networks found";
    if(online()) publish(Online,msg);
    else if(view.ssid[0]) offline("Connection lost");
    else publish(ok?Idle:Failed,msg);
}

void handle(Action action) {
    switch(action) {
    case Join: backoff=5; connect(candidate,true); break;
    case Reconnect:
        clear(candidate);
        if(saved.ssid[0]) connect(saved,false);
        else {
            esp_wifi_disconnect(); hasIP=false; testing=false;
            view.ssid[0]=0; publish(Idle,"No saved network");
        }
        break;
    case Save:
        if(!testing || !online()) {offline("Connect first"); break;}
        if(nvs_set_blob(store,"station",&candidate,sizeof candidate)==ESP_OK &&
           nvs_commit(store)==ESP_OK) {
            saved=candidate; clear(candidate); testing=false;
            publish(Online,"Network saved");
        } else publish(Online,"Save failed. Try again.");
        break;
    case Forget: {
        auto rc=nvs_erase_key(store,"station");
        if((rc!=ESP_OK && rc!=ESP_ERR_NVS_NOT_FOUND) || nvs_commit(store)!=ESP_OK) {
            publish(view.state,"Could not forget network"); break;
        }
        esp_wifi_disconnect();
        wifi_config_t empty{};
        esp_wifi_set_config(WIFI_IF_STA,&empty);
        clear(saved); clear(candidate);
        retry=0; testing=false; hasIP=false; view.ssid[0]=0;
        publish(Idle,"Network forgotten");
        break;
    }
    case Scan: discover(); break;
    case None: break;
    }
}

void worker(void*) {
    if(!init()) {
        publish(Unavailable,"Wi-Fi or storage initialization failed");
        vTaskDelete(nullptr);
        return;
    }
    size_t len=sizeof saved;
    if(nvs_get_blob(store,"station",&saved,&len)!=ESP_OK || len!=sizeof saved ||
       !printable(saved.ssid,1,33) || !printable(saved.pass,8,64)) {
        clear(saved);
        discover();
    } else connect(saved,false);

    for(;;) {
        xSemaphoreTake(gate,portMAX_DELAY);
        Action action=pending;
        if(action==Join) { candidate=requested; clear(requested); }
        pending=None;
        xSemaphoreGive(gate);
        if(action!=None) handle(action);
        auto now=esp_timer_get_time();
        if(view.state==Joining) {
            if(online()) {
                backoff=5;
                publish(Online,testing?"Connected. Save this network?":"Connected");
            } else if(now>=deadline) offline("No address. Check password or signal.");
        } else if(view.state==Online && !hasIP.load()) offline("Connection lost");
        else if(retry && now>=retry && saved.ssid[0]) connect(saved,false);
        vTaskDelay(pdMS_TO_TICKS(150));
    }
}

bool enqueue(Action action,const char* ssid=nullptr,const char* pass=nullptr) {
    if(!gate) return false;
    xSemaphoreTake(gate,portMAX_DELAY);
    bool ok=pending==None && display.state!=Unavailable &&
        (action==Forget || action==Reconnect ||
            (display.state!=Scanning && display.state!=Joining)) &&
        (action!=Save || display.canSave);
    if(ok) {
        if(action==Join) {
            std::strcpy(requested.ssid,ssid);
            std::strcpy(requested.pass,pass);
        }
        pending=action;
    }
    xSemaphoreGive(gate);
    return ok;
}
} // namespace

void start() {
    if(gate) return;
    gate=xSemaphoreCreateMutex();
    if(!gate || xTaskCreatePinnedToCore(worker,"wifi_mgr",6144,nullptr,4,nullptr,0)!=pdPASS)
        display.state=Unavailable;
}
void read(Status& out) {
    if(!gate) { out={}; out.state=Unavailable; return; }
    xSemaphoreTake(gate,portMAX_DELAY);
    out=display;
    xSemaphoreGive(gate);
}
bool scan() {return enqueue(Scan);}
bool join(const char* ssid,const char* password) {
    return printable(ssid,1,33) && printable(password,8,64) && enqueue(Join,ssid,password);
}
bool save() {return enqueue(Save);}
bool forget() {return enqueue(Forget);}
bool reconnect() {return enqueue(Reconnect);}
} // namespace net
