#include "radar.h"
#include "demo.h"
#include "readsb.h"
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <lvgl.h>
#include "config.h"
#include "display.h"
#include "ui.h"
#include "radar_view.h"
#include "local.h"
#if defined(SKYDAR_REQUIRE_PUBLIC) && !defined(SKYDAR_PUBLIC)
#error Missing public configuration
#endif
#if defined(SKYDAR_REQUIRE_LAN) && !defined(SKYDAR_FEED)
#error Missing local receiver configuration
#endif
#ifndef SKYDAR_NTP
#define SKYDAR_NTP "pool.ntp.org"
#endif

using skydar::Frame;
static Frame frame;
static lv_obj_t* panel;
static char selected[12]{};
static bool dirty = true, ready;
static QueueHandle_t updates;

namespace radar { bool clockFrame(ClockFrame&) { return false; } }
void ui_frame_done() {}
bool ui_sweep_visible() { return false; }
int ui_sweep_masks(int16_t[][5],int) { return 0; }

struct Canvas {
    static lv_color_t color(uint16_t v) { lv_color_t c{}; c.full=v; return c; }
    void line(int x,int y,int u,int v,uint16_t col) {
        lv_draw_line_dsc_t d;
        lv_draw_line_dsc_init(&d);
        d.color=color(col);
        d.width=2;
        lv_point_t p[]={{int16_t(x),int16_t(y)},{int16_t(u),int16_t(v)}};
        lv_canvas_draw_line(panel,p,2,&d);
    }
    void circle(int x,int y,int r,uint16_t col) {
        lv_draw_arc_dsc_t d;
        lv_draw_arc_dsc_init(&d);
        d.color=color(col);
        d.width=2;
        lv_canvas_draw_arc(panel,x,y,r,0,360,&d);
    }
    void label(int x,int y,const char* s,uint16_t col) {
        lv_draw_label_dsc_t d;
        lv_draw_label_dsc_init(&d);
        d.color=color(col);
        d.align=LV_TEXT_ALIGN_CENTER;
        int w=2*(x<240?x:480-x);
        lv_canvas_draw_text(panel,x-w/2,y-8,w,&d,s);
    }
};

void ui_create() {
    auto buf=ps_malloc(480*480*sizeof(lv_color_t));
    if (!buf) { Serial.println("No canvas memory"); return; }
    panel=lv_canvas_create(lv_scr_act());
    lv_canvas_set_buffer(panel,buf,480,480,LV_IMG_CF_TRUE_COLOR);
    lv_obj_center(panel);
    lv_obj_add_flag(panel,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(panel,[](lv_event_t*) {
        lv_point_t p;
        lv_indev_get_point(lv_indev_get_act(),&p);
        int i=skydar::pick(frame,p.x,p.y);
        snprintf(selected,sizeof selected,"%s",i<0?"":frame.targets[i].identity);
        dirty=true;
    },LV_EVENT_CLICKED,nullptr);
}

struct Snapshot { Frame data; uint32_t received; };
#if defined(SKYDAR_FEED) || defined(SKYDAR_PUBLIC)
#if defined(SKYDAR_PUBLIC) && defined(SKYDAR_FEED)
#error Select only one aircraft source
#endif
#ifdef SKYDAR_PUBLIC
#include "internet.h"
constexpr float disconnectAfter=200;
#else
constexpr float disconnectAfter=15;
#endif
static void fetchTask(void*) {
    auto body=static_cast<char*>(ps_malloc(256*1024));
#ifdef SKYDAR_PUBLIC
    if (body) skydar::pollInternet(body,updates);
    vTaskDelete(nullptr);
#else
    for (;;) {
        Snapshot result{};
        result.data.offline=true;
        if (body && WiFi.status()==WL_CONNECTED && time(nullptr)>1577836800) {
            WiFiClient client;
            HTTPClient http;
            http.useHTTP10(true);
            http.setTimeout(3000);
            http.setConnectTimeout(3000);
            if (http.begin(client,SKYDAR_FEED) && http.GET()==200) {
                int n=http.getSize();
                if (n>0 && n<=256*1024 && http.getStream().readBytes(body,n)==size_t(n))
                    skydar::decode(result.data,body,n,SKYDAR_LAT,SKYDAR_LON,time(nullptr));
            }
            http.end();
        }
        result.received=millis();
        xQueueOverwrite(updates,&result);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
#endif
}
#endif

void setup() {
    Serial.begin(115200);
    frame.offline=true;
    if (!display::begin() || !panel) return;
    display::setBrightness(155);
    ready=true;
#if defined(SKYDAR_FEED) || defined(SKYDAR_PUBLIC)
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(SKYDAR_SSID,SKYDAR_PASSWORD);
    configTime(0,0,SKYDAR_NTP);
    updates=xQueueCreate(1,sizeof(Snapshot));
    if (updates) xTaskCreate(fetchTask,"aircraft",24576,nullptr,1,nullptr);
#endif
}

void loop() {
    if (!ready) { delay(500); return; }
    display::loop();
    static uint32_t tick;
    uint32_t now=millis();
    if (dirty || now-tick>=1000) {
        tick=now;
        dirty=false;
#if defined(SKYDAR_FEED) || defined(SKYDAR_PUBLIC)
        static Snapshot last{};
        static bool valid=false, failed=true;
        Snapshot next;
        if (updates && xQueueReceive(updates,&next,0)==pdTRUE) {
            failed=next.data.offline;
            if (!failed) { last=next; valid=true; }
        }
        now=millis();
        float elapsed=(now-last.received)/1000.f;
        if (elapsed>300) valid=false;
        frame=valid?last.data:Frame{};
        frame.offline=!valid || failed || elapsed>disconnectAfter || WiFi.status()!=WL_CONNECTED;
#ifdef SKYDAR_PUBLIC
        frame.snapshot=true;
        frame.snapshotAge=valid?last.data.snapshotAge+int(elapsed):-1;
#endif
        int k=0;
        for (int j=0;j<frame.count;j++) {
            auto t=frame.targets[j];
            t.ageSec+=elapsed;
            if (t.ageSec<=300) frame.targets[k++]=t;
        }
        frame.count=k;
#else
        skydar::simulate(frame,now/1000);
#endif
        int id=-1;
        for(int j=0;j<frame.count;j++)
            if (*selected && !strcmp(selected,frame.targets[j].identity)) id=j;
        if (id<0) selected[0]=0;
        lv_canvas_fill_bg(panel,lv_color_black(),LV_OPA_COVER);
        Canvas canvas;
        skydar::draw(canvas,frame,id);
    }
    delay(3);
}
