#include <stdbool.h>
#include <stdatomic.h>
#include "driver/gpio.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"
#include "bars.h"

static atomic_uint marker = UINT32_MAX;

void mark_touch(unsigned x, unsigned y) {
    atomic_store_explicit(&marker, x | (y << 16), memory_order_relaxed);
}

static bool fill(esp_lcd_panel_handle_t panel, void *dst, int pos, int bytes, void *ctx) {
    draw_rows(dst, pos / WIDTH, bytes / sizeof row,
              atomic_load_explicit(&marker, memory_order_relaxed));
    return false;
}

esp_err_t start_rgb(void) {
    init_bars();
    const esp_lcd_rgb_panel_config_t cfg = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = 16000000, .h_res = WIDTH, .v_res = HEIGHT,
            .hsync_pulse_width = 4, .hsync_back_porch = 8, .hsync_front_porch = 8,
            .vsync_pulse_width = 4, .vsync_back_porch = 8, .vsync_front_porch = 8,
            .flags.pclk_active_neg = true,
        },
        .data_width = 16, .bits_per_pixel = 16,
        .hsync_gpio_num = 39, .vsync_gpio_num = 41,
        .de_gpio_num = 40, .pclk_gpio_num = 42, .disp_gpio_num = -1,
        .data_gpio_nums = {8,3,46,9,1, 5,6,7,15,16,4, 45,48,47,21,14},
        .bounce_buffer_size_px = WIDTH * 10, .flags.no_fb = true,
    };
    const esp_lcd_rgb_panel_event_callbacks_t cb = {.on_bounce_empty = fill};
    esp_lcd_panel_handle_t panel;
    esp_err_t rc = esp_lcd_new_rgb_panel(&cfg, &panel);
    if (rc == ESP_OK) rc = esp_lcd_rgb_panel_register_event_callbacks(panel, &cb, NULL);
    if (rc == ESP_OK) rc = esp_lcd_panel_reset(panel);
    if (rc == ESP_OK) rc = esp_lcd_panel_init(panel);
    if (rc == ESP_OK) rc = gpio_set_direction(2, GPIO_MODE_OUTPUT);
    if (rc == ESP_OK) rc = gpio_set_level(2, 1);
    return rc;
}
