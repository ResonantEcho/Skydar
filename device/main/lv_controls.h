#pragma once
#ifdef SKYDAR_LVGL
#include <lvgl.h>
#include "canvas.h"

// Only the render task owns these widgets. GT911 releases still use the
// existing dispatcher. LVGL never owns the LCD or either scanout buffer.
namespace lvmenu {
struct Rows {
    lv_display_t* display=nullptr;
    lv_obj_t *titles[4]{}, *values[4]{}, *arrows[4]{};
    uint16_t* dest=nullptr;
    static void flush(lv_display_t* d,const lv_area_t* a,uint8_t* src) {
        auto& self=*static_cast<Rows*>(lv_display_get_user_data(d));
        int bytes=2*lv_area_get_width(a);
        for(int y=a->y1;y<=a->y2;y++,src+=bytes)
            std::memcpy(self.dest+(98+y)*800+20+a->x1,src,bytes);
        lv_display_flush_ready(d);
    }
    static lv_obj_t* label(lv_obj_t* parent,int x,const lv_font_t* font) {
        auto obj=lv_label_create(parent);
        lv_obj_set_style_text_font(obj,font,0);
        lv_obj_align(obj,LV_ALIGN_LEFT_MID,x,0);
        return obj;
    }
    bool init() {
        auto tile=std::malloc(760*16*2);
        if(!tile) return false;
        lv_init();
        display=lv_display_create(760,294);
        lv_display_set_user_data(display,this);
        lv_display_set_color_format(display,LV_COLOR_FORMAT_RGB565);
        lv_display_set_buffers(display,tile,nullptr,760*16*2,LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(display,flush);
        auto root=lv_display_get_screen_active(display);
        lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
        for(int i=0;i<4;i++) {
            auto row=lv_button_create(root);
            lv_obj_remove_style_all(row);
            lv_obj_set_pos(row,0,76*i);
            lv_obj_set_size(row,760,66);
            lv_obj_set_style_radius(row,15,0);
            lv_obj_set_style_bg_opa(row,LV_OPA_COVER,0);
            titles[i]=label(row,23,&lv_font_montserrat_18);
            values[i]=label(row,307,&lv_font_montserrat_16);
            arrows[i]=label(row,717,&lv_font_montserrat_18);
            lv_label_set_text_static(arrows[i],">");
        }
        return true;
    }
    bool draw(Canvas& c,const char** names,const char** data) {
        if(!display && !init()) return false;
        dest=c.pixels;
        auto color=[&](unsigned v){
            unsigned p=c.ink(v);
            return lv_color_make((p>>11)*255/31,((p>>5)&63)*255/63,(p&31)*255/31);
        };
        auto root=lv_display_get_screen_active(display);
        lv_obj_set_style_bg_color(root,color(sky::bg),0);
        for(int i=0;i<4;i++) {
            lv_obj_set_style_bg_color(lv_obj_get_parent(titles[i]),color(0x122940),0);
            lv_obj_set_style_text_color(titles[i],color(i==3?sky::coral:sky::ice),0);
            lv_obj_set_style_text_color(values[i],color(sky::muted),0);
            lv_obj_set_style_text_color(arrows[i],color(sky::aqua),0);
            lv_label_set_text_static(titles[i],names[i]);
            char buf[28];
            std::snprintf(buf,sizeof buf,"%.27s",data[i]);
            if(std::strcmp(lv_label_get_text(values[i]),buf)) lv_label_set_text(values[i],buf);
        }
        lv_obj_invalidate(root);
        lv_refr_now(display);
        dest=nullptr;
        return true;
    }
};
inline Rows rows;
}
#endif
