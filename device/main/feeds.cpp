#include "updates.h"
#include "esp_app_desc.h"
#include "feeds.h"
#include "wifi.h"
#include <cstring>
#include <strings.h>
#include <ctime>
#include <cstdio>
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace live {
namespace {
struct Body { char* dest; size_t space; int64_t deadline; bool failed; char* retry; };
esp_err_t receive(esp_http_client_event_t* event) {
    auto& b=*static_cast<Body*>(event->user_data);
    if(esp_timer_get_time()>b.deadline) b.failed=true;
    if(event->event_id==HTTP_EVENT_ON_HEADER && event->header_key && event->header_value &&
       !strcasecmp(event->header_key,"Retry-After")) {
        size_t n=strnlen(event->header_value,16);
        if(n<16) std::memcpy(b.retry,event->header_value,n+1);
        else b.retry[0]=0;
    }
    if(event->event_id==HTTP_EVENT_ON_DATA && event->data_len>0) {
        size_t n=event->data_len;
        if(n>=b.space || std::memchr(event->data,0,n)) b.failed=true;
        if(!b.failed) {
            std::memcpy(b.dest,event->data,n);
            b.dest+=n;
            b.space-=n;
        }
    }
    return b.failed ? ESP_FAIL : ESP_OK;
}
SemaphoreHandle_t lock;
char query[65]{};
unsigned revision=0;
bool personalMode=defaultPersonal;
Snapshot published,working;
bool publish(unsigned id) {
    xSemaphoreTake(lock,portMAX_DELAY);
    bool valid=id==revision;
    if(valid) published=working;
    xSemaphoreGive(lock);
    return valid;
}
void worker(void*) {
    static net::Status wifi;
    unsigned id=0;
    bool personal=defaultPersonal;
    char location[65]{};
    double lat=0,lon=0;
    bool synced=false;
    char network[33]{};
    time_t lookup=0,radar=0,forecast=0;
    for(;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        xSemaphoreTake(lock,portMAX_DELAY);
        if(id!=revision) {
            id=revision;
            std::memcpy(location,query,sizeof location);
            personal=personalMode;
            working=published;
            lookup=radar=0;
            if(!*working.city) forecast=0;
        }
        xSemaphoreGive(lock);
        const bool checking=updates::state.load()==updates::Pending;
        if(!*location && !checking) continue;
        net::read(wifi);
        if(wifi.state!=net::Online) {
            if(checking) updates::state=updates::Offline;
            continue;
        }
        if(!synced) {
            esp_sntp_config_t config=ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
            synced=esp_netif_sntp_init(&config)==ESP_OK;
        }
        auto now=std::time(nullptr);
        if(now<1700000000) {
            if(checking) updates::state=updates::Clock;
            continue;
        }
        if(checking) {
            char body[48]{};
            int status=get(updates::channel,body,sizeof body);
            updates::state=status==200?updates::compare(esp_app_get_description()->version,body):updates::Failed;
            now=std::time(nullptr);
        }
        if(!*location) continue;
        const bool automatic=!std::strcmp(location,autoLocation);
        if(automatic && std::strcmp(network,wifi.ssid)) {
            std::memcpy(network,wifi.ssid,sizeof network);
            working={};
            working.status="Finding IP location";
            forecast=lookup=radar=0;
            if(!publish(id)) continue;
        }
        if(!*working.city) {
            if(now<lookup) continue;
            working.status="Finding location";
            if(!publish(id)) continue;
            if(!resolve(location,lat,lon,working.city,sizeof working.city)) {
                working.city[0]=0;
                working.status=automatic?"IP lookup unavailable":"Check city or try ZIP";
                lookup=now+300;
                publish(id);
                continue;
            }
            working.lat=lat; working.lon=lon;
            working.status=nullptr;
            if(!publish(id)) continue;
        }
        if(now>=radar) {
            std::uint32_t retryAt=0;
            int code=aircraft(lat,lon,working.tracks,retryAt,personal);
            if(code==200) working.fetched=std::time(nullptr);
            std::snprintf(working.traffic,sizeof working.traffic,"%s",
                          code==200?"No tracks in range":"Aircraft unavailable");
            // A persisted budget delay can outlast a reboot or location change.
            // Use its deadline rather than probing NVS every 30 seconds.
            radar=retryAt ? time_t(retryAt) : std::time(nullptr)+(personal?(code==200?15:60):180);
            working.retryAt=retryAt;
            if(!publish(id)) continue;
        }
        if(now>=forecast) {
            bool ok=weather(lat,lon,working.data);
            forecast=std::time(nullptr)+(ok && working.data.weatherTime && working.data.airTime?900:300);
            publish(id);
        }
    }
}
}
int get(const char* url,char* out,size_t cap) {
    char ignored[16]{};
    return get(url,out,cap,ignored);
}
int get(const char* url,char* out,size_t cap,char (&retry)[16]) {
    retry[0]=0;
    if(!cap || std::strncmp(url,"https://",8)) return -1;
    *out=0;
    Body body{out,cap,esp_timer_get_time()+25000000,false,retry};
    esp_http_client_config_t cfg{};
    cfg.url=url;
    cfg.crt_bundle_attach=esp_crt_bundle_attach;
    cfg.timeout_ms=url==updates::channel?4000:10000;
    cfg.disable_auto_redirect=true;
    cfg.user_agent="Skydar/1.0 (github.com/ResonantEcho/Skydar)";
    cfg.event_handler=receive;
    cfg.user_data=&body;
    auto client=esp_http_client_init(&cfg);
    if(!client) return -1;
    auto result=esp_http_client_perform(client);
    int code=esp_http_client_get_status_code(client);
    if(code!=429 && (result!=ESP_OK || body.failed || !esp_http_client_is_complete_data_received(client))) code=-1;
    esp_http_client_cleanup(client);
    *body.dest=0;
    return code;
}
void change(const char* location) {
    if(!lock) return;
    xSemaphoreTake(lock,portMAX_DELAY);
    ++revision;
    std::snprintf(query,sizeof query,"%s",location);
    published={};
    if(*query) {
        char label[48];
        resolve(query,published.lat,published.lon,label,sizeof label,true);
        published.status="Syncing clock";
    }
    xSemaphoreGive(lock);
}
void selectSource(bool personal) {
    if(!lock) return;
    xSemaphoreTake(lock,portMAX_DELAY);
    if(personalMode!=personal) {
        personalMode=personal;
        ++revision;
        published.tracks={};
        published.fetched=published.retryAt=0;
        std::strcpy(published.traffic,"Loading aircraft");
    }
    xSemaphoreGive(lock);
}
void start(const char* location) {
    lock=xSemaphoreCreateMutex();
    change(location);
    if(!lock || xTaskCreatePinnedToCore(worker,"feeds",18432,nullptr,3,nullptr,0)!=pdPASS) {
        updates::state=updates::Unavailable;
        published.status="Restart display";
    }
}
void read(Snapshot& out) {
    if(lock) xSemaphoreTake(lock,portMAX_DELAY);
    out=published;
    if(lock) xSemaphoreGive(lock);
    if(out.retryAt) out.countdown(std::time(nullptr));
}
}
