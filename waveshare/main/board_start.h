#pragma once
#include "bsp/esp-bsp.h"
#include "esp_lv_adapter.h"

inline bool lock_panel() {
    return bsp_display_lock(1000) == ESP_OK;
}
inline void unlock_panel() {
    bsp_display_unlock();
}

// The panel is physically 480 x 800. Rotate once at the adapter layer.
// The GT911 uses unmirrored portrait coordinates in the stock BSP.
inline bool start_panel() {
    bsp_display_cfg_t cfg{};
    esp_lv_adapter_config_t defaults = ESP_LV_ADAPTER_DEFAULT_CONFIG();
    cfg.lv_adapter_cfg = defaults;
    cfg.rotation = ESP_LV_ADAPTER_ROTATE_90;
    cfg.tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_TRIPLE_PARTIAL;
    cfg.touch_flags.swap_xy = 0;
    cfg.touch_flags.mirror_x = 0;
    cfg.touch_flags.mirror_y = 0;
    lv_display_t* display = bsp_display_start_with_config(&cfg);
    if (!display || !bsp_display_get_input_dev() || !lock_panel()) return false;
    const bool landscape = lv_display_get_horizontal_resolution(display) == 800 &&
                           lv_display_get_vertical_resolution(display) == 480;
    unlock_panel();
    return landscape && bsp_display_backlight_on() == ESP_OK;
}
inline void run_panel() {}
