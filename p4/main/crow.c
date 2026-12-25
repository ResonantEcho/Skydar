// Elecrow CrowPanel Advance 5" P4 V1.0. Pin and timing references in docs/P4.md.
#include <string.h>
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

static i2c_master_dev_handle_t touch;
static esp_lcd_panel_handle_t lcd;
static uint32_t millis_now(void) { return (uint32_t)(esp_timer_get_time()/1000); }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *pixels) {
    // RGB panel copies the region into its own PSRAM framebuffer synchronously.
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(lcd,a->x1,a->y1,a->x2+1,a->y2+1,pixels));
    lv_display_flush_ready(d);
}

static i2c_master_dev_handle_t attach(i2c_master_bus_handle_t bus, uint8_t addr) {
    i2c_device_config_t cfg = {.dev_addr_length=I2C_ADDR_BIT_LEN_7,
        .device_address=addr,.scl_speed_hz=100000};
    i2c_master_dev_handle_t dev;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus,&cfg,&dev));
    return dev;
}

static void read_touch(lv_indev_t *input, lv_indev_data_t *out) {
    (void)input;
    static lv_point_t pos;
    static bool down;
    static uint32_t last;
    // GT911 status followed by the first contact. Acknowledge only ready frames.
    uint8_t reg[]={0x81,0x4e,0}, data[9];
    if(i2c_master_transmit_receive(touch,reg,2,data,sizeof data,25)==ESP_OK &&
       (data[0]&0x80)) {
        int x=data[2]+256*data[3], y=data[4]+256*data[5];
        down=(data[0]&15)==1 && x<800 && y<480;
        if(down) { pos.x=x; pos.y=y; }
        last=millis_now();
        if(i2c_master_transmit(touch,reg,3,25)!=ESP_OK) down=false;
    }
    if(millis_now()-last>250) down=false;
    out->point=pos;
    out->state=down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

bool start_panel(void) {
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t cfg={.i2c_port=0,.sda_io_num=45,.scl_io_num=46,
        .clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=true};
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg,&bus));
    // Hold INT low during reset to select 0x5d. Release INT after synchronization.
    const int rst=36, irq=42;
    ESP_ERROR_CHECK(gpio_set_direction(rst,GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(rst,0));
    ESP_ERROR_CHECK(gpio_set_direction(irq,GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(irq,0));
    vTaskDelay(pdMS_TO_TICKS(30));
    ESP_ERROR_CHECK(gpio_set_level(rst,1));
    vTaskDelay(pdMS_TO_TICKS(80));
    ESP_ERROR_CHECK(gpio_set_direction(irq,GPIO_MODE_INPUT));
    vTaskDelay(pdMS_TO_TICKS(60));
    int addr=i2c_master_probe(bus,0x5d,50)==ESP_OK ? 0x5d : 0x14;
    if(i2c_master_probe(bus,addr,50)!=ESP_OK || i2c_master_probe(bus,0x2f,50)!=ESP_OK)
        return false;
    touch=attach(bus,addr);
    i2c_master_dev_handle_t light=attach(bus,0x2f);
    esp_lcd_rgb_panel_config_t panel={
        .clk_src=LCD_CLK_SRC_DEFAULT,
        .timings={.pclk_hz=18000000,.h_res=800,.v_res=480,
            .hsync_pulse_width=4,.hsync_back_porch=8,.hsync_front_porch=8,
            .vsync_pulse_width=4,.vsync_back_porch=16,.vsync_front_porch=16,
            .flags={.pclk_active_neg=true,.pclk_idle_high=true}},
        .data_width=16,.bits_per_pixel=16,.num_fbs=1,
        .hsync_gpio_num=40,.vsync_gpio_num=41,.de_gpio_num=2,.pclk_gpio_num=3,
        .disp_gpio_num=-1,.data_gpio_nums={8,7,6,5,4,14,13,12,11,10,9,19,18,17,16,15},
        .flags.fb_in_psram=true};
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel,&lcd));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd));
    ESP_ERROR_CHECK(esp_lcd_panel_init(lcd));
    lv_init();
    lv_tick_set_cb(millis_now);
    lv_display_t *d=lv_display_create(800,480);
    const size_t size=800*40*2;
    void *buf=heap_caps_malloc(size,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    if(!d || !buf) return false;
    lv_display_set_flush_cb(d,flush);
    lv_display_set_buffers(d,buf,NULL,size,LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_indev_t *pointer=lv_indev_create();
    if(!pointer) return false;
    lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer,read_touch);
    const uint8_t brightness[]={0x20,75};
    return i2c_master_transmit(light,brightness,2,50)==ESP_OK;
}

void run_panel(void) {
    for(;;) {
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(10)+1);
    }
}
