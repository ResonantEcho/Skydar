#include <board_start.h>
#if defined(SKYDAR_CROW) && __has_include("local.h")
#include "local.h"
#endif
#include <ctime>
#include "station.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "lvgl.h"

namespace {
skydar::Station ui;
lv_point_t origin;
struct Display {
    lv_layer_t* layer;
    void box(int x,int y,int w,int h,unsigned rgb) {
        lv_draw_rect_dsc_t d;
        lv_draw_rect_dsc_init(&d);
        d.bg_color=lv_color_hex(rgb);
        d.bg_opa=LV_OPA_COVER;
        lv_area_t a{x,y,x+w-1,y+h-1};
        lv_draw_rect(layer,&d,&a);
    }
    void circle(int x,int y,int r,unsigned rgb,int width) {
        lv_draw_rect_dsc_t d;
        lv_draw_rect_dsc_init(&d);
        d.bg_opa=LV_OPA_TRANSP;
        d.radius=LV_RADIUS_CIRCLE;
        d.border_color=lv_color_hex(rgb);
        d.border_width=width;
        d.border_opa=LV_OPA_COVER;
        lv_area_t a{x-r,y-r,x+r,y+r};
        lv_draw_rect(layer,&d,&a);
    }
    void line(int x,int y,int u,int v,unsigned rgb,int width) {
        lv_draw_line_dsc_t d;
        lv_draw_line_dsc_init(&d);
        d.color=lv_color_hex(rgb);
        d.p1.x=x; d.p1.y=y; d.p2.x=u; d.p2.y=v;
        d.width=width;
        lv_draw_line(layer,&d);
    }
    void text(int x,int y,const char* s,int size,unsigned rgb) {
        lv_draw_label_dsc_t d;
        lv_draw_label_dsc_init(&d);
        d.font=size==28?&lv_font_montserrat_28:size==20?&lv_font_montserrat_20:&lv_font_montserrat_16;
        d.text=s;
        d.text_local=1;
        d.color=lv_color_hex(rgb);
        lv_area_t a{x,y,799,y+size+12};
        lv_draw_label(layer,&d,&a);
    }
};

int angle;
void tick(lv_timer_t* timer) {
    auto screen=static_cast<lv_obj_t*>(lv_timer_get_user_data(timer));
    auto ms=esp_timer_get_time()/1000;
#ifdef SKYDAR_CROW
    if(ui.online) {
        auto now=std::time(nullptr);
        bool changed=station_read(ui.data);
        if(changed || now/60!=ui.now/60) lv_obj_invalidate(screen);
        ui.now=now;
    }
#endif
    if(ui.page!=skydar::Radar) return;
    unsigned seconds=ms/1000;
    angle=(ms%6000)*360/6000;
    if(ui.radar.seconds!=seconds) {
        ui.radar.refresh(seconds);
        lv_obj_invalidate(screen);
    } else {
        lv_area_t area{25,25,455,455};
        lv_obj_invalidate_area(screen,&area);
    }
}
}

extern "C" void app_main() {
    if(!start_panel() || !lock_panel()) {
        ESP_LOGE("Skydar","Display startup failed");
        return;
    }
    auto disp=lv_display_get_default();
    if(!disp || lv_display_get_horizontal_resolution(disp)!=800 ||
       lv_display_get_vertical_resolution(disp)!=480) {
        ESP_LOGE("Skydar","Expected landscape 800 x 480");
        unlock_panel();
        return;
    }
    auto screen=lv_screen_active();
    lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(screen,LV_OBJ_FLAG_CLICKABLE);
    ui.radar.refresh(0);
#if defined(SKYDAR_CROW) && defined(SKYDAR_SSID)
    ui.online=true;
    ui.data={};
    ui.failed=!station_start(SKYDAR_SSID,SKYDAR_PASS);
#endif
    lv_obj_add_event_cb(screen,[](lv_event_t* e) {
        Display display{lv_event_get_layer(e)};
        skydar::render(display,ui,angle);
    },LV_EVENT_DRAW_MAIN,nullptr);
    auto pointer=[](lv_event_t* e) {
        auto input=lv_indev_active();
        if(!input) return;
        lv_point_t p;
        lv_indev_get_point(input,&p);
        if(lv_event_get_code(e)==LV_EVENT_PRESSED) { origin=p; return; }
        ui.release(origin.x,origin.y,p.x,p.y);
        ui.radar.refresh(esp_timer_get_time()/1000000);
        lv_obj_invalidate(lv_event_get_target_obj(e));
    };
    lv_obj_add_event_cb(screen,pointer,LV_EVENT_PRESSED,nullptr);
    lv_obj_add_event_cb(screen,pointer,LV_EVENT_RELEASED,nullptr);
    lv_timer_create(tick,100,screen);
    lv_obj_invalidate(screen);
    unlock_panel();
    run_panel();
}
