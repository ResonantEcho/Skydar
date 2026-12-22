#pragma once
#include <Preferences.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include "budget.h"
#include "bounded.h"
#include "readsb.h"

namespace skydar {
struct Response {
    Body body;
    char retry[40]{};
};

inline esp_err_t receiveEvent(esp_http_client_event_t* e) {
    auto& r=*static_cast<Response*>(e->user_data);
    if (e->event_id==HTTP_EVENT_ON_HEADER && e->header_key && e->header_value &&
        !strcasecmp(e->header_key,"Retry-After")) {
        if (strlen(e->header_value)<sizeof r.retry) strcpy(r.retry,e->header_value);
        else r.retry[0]=0;
    }
    if (e->event_id==HTTP_EVENT_ON_DATA)
        r.body.append(static_cast<const char*>(e->data),e->data_len);
    return ESP_OK;
}

// One task owns the schedule. Persist the reservation before starting TLS.
inline void pollInternet(char* storage, QueueHandle_t queue) {
    Preferences prefs;
    if (!prefs.begin("skydar",false)) return;
    Budget budget{prefs.getUInt("next",0)};
    char url[128];
    static_assert(SKYDAR_LAT>=-90 && SKYDAR_LAT<=90 && SKYDAR_LON>=-180 && SKYDAR_LON<=180,
                  "Invalid radar center");
    // Query one extra mile to cover rounding. Filter locally to 50 NM.
    snprintf(url,sizeof url,"https://api.adsb.lol/v2/point/%.2f/%.2f/51",
             double(SKYDAR_LAT),double(SKYDAR_LON));
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        const auto now=time(nullptr);
        if (WiFi.status()!=WL_CONNECTED || now<1577836800 || now>4102444800LL ||
            !budget.reserve(now)) continue;
        if (prefs.putUInt("next",budget.next)!=sizeof(uint32_t)) return;
        Snapshot result{};
        result.data.offline=true;
        Response response{{storage,256*1024}};
        esp_http_client_config_t cfg{};
        cfg.url=url;
        cfg.crt_bundle_attach=esp_crt_bundle_attach;
        cfg.timeout_ms=8000;
        cfg.disable_auto_redirect=true;
        cfg.event_handler=receiveEvent;
        cfg.user_data=&response;
        cfg.user_agent="Skydar/0.2 (github.com/ResonantEcho/Skydar)";
        auto client=esp_http_client_init(&cfg);
        if (client) {
            esp_http_client_set_header(client,"Accept-Encoding","identity");
            auto err=esp_http_client_perform(client);
            int status=esp_http_client_get_status_code(client);
            bool complete=esp_http_client_is_complete_data_received(client);
            esp_http_client_cleanup(client);
            if (status==429) {
                budget.throttle(time(nullptr),response.retry);
                if (prefs.putUInt("next",budget.next)!=sizeof(uint32_t)) return;
            } else if (err==ESP_OK && complete && status==200 && !response.body.failed) {
                decodePublic(result.data,storage,response.body.size,SKYDAR_LAT,SKYDAR_LON,time(nullptr));
            }
        }
        result.received=millis();
        xQueueOverwrite(queue,&result);
    }
}
} // namespace skydar
