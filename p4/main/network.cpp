#include "parse.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_wifi.h"
#include "esp_netif_sntp.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

namespace {
QueueHandle_t snapshots;
EventGroupHandle_t state;
constexpr int connected=1;
struct Response {
    char text[8192];
    size_t used;
    bool overflow;
};
esp_err_t onData(esp_http_client_event_t* e) {
    if(e->event_id!=HTTP_EVENT_ON_DATA) return ESP_OK;
    auto& r=*static_cast<Response*>(e->user_data);
    if(e->data_len<0 || size_t(e->data_len)>=sizeof r.text-r.used ||
       memchr(e->data,0,e->data_len)) { r.overflow=true; return ESP_FAIL; }
    memcpy(r.text+r.used,e->data,e->data_len);
    r.used+=e->data_len;
    return ESP_OK;
}

bool fetch(bool air,skydar::Conditions& data) {
    static Response r;
    memset(&r,0,sizeof r);
    esp_http_client_config_t config{};
    config.url=air?
        "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=37.64&longitude=-121.00"
        "&timeformat=unixtime&current=us_aqi,pm2_5,ozone":
        "https://api.open-meteo.com/v1/forecast?latitude=37.64&longitude=-121.00"
        "&timezone=America%2FLos_Angeles&timeformat=unixtime&temperature_unit=fahrenheit&wind_speed_unit=mph"
        "&current=temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,pressure_msl,weather_code"
        "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=7";
    config.timeout_ms=10000;
    config.disable_auto_redirect=true;
    config.crt_bundle_attach=esp_crt_bundle_attach;
    config.event_handler=onData;
    config.user_data=&r;
    auto h=esp_http_client_init(&config);
    if(!h) return false;
    bool ok=esp_http_client_perform(h)==ESP_OK && esp_http_client_get_status_code(h)==200 &&
        !r.overflow && r.used && skydar::decode(r.text,air,time(nullptr),data);
    esp_http_client_cleanup(h);
    return ok;
}
void event(void*,esp_event_base_t base,int32_t id,void*) {
    if(base==IP_EVENT && id==IP_EVENT_STA_GOT_IP) xEventGroupSetBits(state,connected);
    else xEventGroupClearBits(state,connected);
}
void worker(void*) {
    skydar::Conditions data{};
    time_t next[2]={};
    bool started=false;
    for(;;) {
        if(!(xEventGroupGetBits(state)&connected)) {
            esp_wifi_connect();
            xEventGroupWaitBits(state,connected,pdFALSE,pdFALSE,pdMS_TO_TICKS(30000));
            continue;
        }
        if(!started) {
            esp_sntp_config_t cfg=ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
            started=esp_netif_sntp_init(&cfg)==ESP_OK;
        }
        if(started && time(nullptr)>1700000000) {
            for(int i=0;i<2;i++) if(time(nullptr)>=next[i]) {
                bool ok=fetch(i,data);
                next[i]=time(nullptr)+(ok?(i?3600:900):300);
                if(ok) xQueueOverwrite(snapshots,&data);
                else ESP_LOGW("Skydar","%s unavailable",i?"AQI":"Weather");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
}

bool station_read(skydar::Conditions& out) {
    return snapshots && xQueueReceive(snapshots,&out,0)==pdTRUE;
}
bool station_start(const char* ssid,const char* pass) {
    wifi_config_t config{};
    if(!*ssid || strlen(ssid)>sizeof config.sta.ssid || strlen(pass)<8 ||
       strlen(pass)>63) return false;
    memcpy(config.sta.ssid,ssid,strlen(ssid));
    memcpy(config.sta.password,pass,strlen(pass));
    config.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    snapshots=xQueueCreate(1,sizeof(skydar::Conditions));
    state=xEventGroupCreate();
    if(!state || !snapshots || nvs_flash_init()!=ESP_OK || esp_netif_init()!=ESP_OK ||
       esp_event_loop_create_default()!=ESP_OK || !esp_netif_create_default_wifi_sta()) return false;
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    return esp_wifi_init(&init)==ESP_OK &&
        esp_wifi_set_storage(WIFI_STORAGE_RAM)==ESP_OK &&
        esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,event,nullptr)==ESP_OK &&
        esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,event,nullptr)==ESP_OK &&
        esp_wifi_set_mode(WIFI_MODE_STA)==ESP_OK &&
        esp_wifi_set_config(WIFI_IF_STA,&config)==ESP_OK && esp_wifi_start()==ESP_OK &&
        xTaskCreate(worker,"forecast",14336,nullptr,3,nullptr)==pdPASS;
}
