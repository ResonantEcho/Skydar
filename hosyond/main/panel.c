#include <stdbool.h>
#include <stdatomic.h>
#include "driver/gpio.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"
#include <string.h>
#include "esp_heap_caps.h"

enum { WIDTH = 800, HEIGHT = 480 };
static uint16_t *buffers[2];
static atomic_int pending = -1;
static int active;
#ifdef SKYDAR_DEVICE
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
static SemaphoreHandle_t wake;
void panel_wake(void) {
    if(wake) xSemaphoreGive(wake);
}
void panel_wait(void) {
    if(wake) xSemaphoreTake(wake,pdMS_TO_TICKS(30));
    else vTaskDelay(pdMS_TO_TICKS(2));
}
static atomic_uint repeats;
unsigned radar_repeats(void) {
    return atomic_load_explicit(&repeats,memory_order_relaxed);
}
#endif

extern void render_frame(uint16_t *pixels,unsigned ms);

// Single producer. The ISR releases the previous frame only at a frame boundary.
bool present(unsigned ms) {
    if (atomic_load_explicit(&pending, memory_order_acquire) >= 0) return false;
    int next = 1-active;
    render_frame(buffers[next],ms);
    atomic_store_explicit(&pending,next,memory_order_release);
    return true;
}

static bool fill(esp_lcd_panel_handle_t panel, void *dst, int pos, int bytes, void *ctx) {
    bool yield=false;
    if (!pos) {
        int next = atomic_load_explicit(&pending,memory_order_acquire);
        if (next>=0) {
            active = next;
            atomic_store_explicit(&pending,-1,memory_order_release);
#ifdef SKYDAR_DEVICE
            // A published frame is only possible after panel startup.
            if(wake) {
                BaseType_t higher=pdFALSE;
                xSemaphoreGiveFromISR(wake,&higher);
                yield=higher==pdTRUE;
            }
#endif
        }
#ifdef SKYDAR_DEVICE
        else atomic_fetch_add_explicit(&repeats,1,memory_order_relaxed);
#endif
    }
    memcpy(dst,buffers[active]+pos,bytes);
    return yield;
}

esp_err_t start_rgb(void) {
#ifdef SKYDAR_DEVICE
    wake=xSemaphoreCreateBinary();
#endif
    for (int i=0;i<2;i++) {
        buffers[i]=heap_caps_malloc(WIDTH*HEIGHT*sizeof(uint16_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if (!buffers[i]) return ESP_ERR_NO_MEM;
    }
    render_frame(buffers[0],0);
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

