// Shared Hosyond station driver. Device mode runs until reset.
#include <stdbool.h>
#ifdef SKYDAR_DEVICE
#include <stdatomic.h>
static atomic_uint touch_errors;
void device_init(void);
void display_ready(void);
unsigned frame_interval_us(void);
unsigned radar_repeats(void);
void radar_sample(bool radar,unsigned start,unsigned end,unsigned repeated,unsigned errors,bool separate);
#ifndef SKYDAR_PERF
#define SKYDAR_PERF 0
#endif
#endif
#include "esp_err.h"
#include "esp_timer.h"
esp_err_t start_rgb(void);
#include <stdbool.h>
bool present(unsigned ms);
void release_touch(int x,int y,int u,int v);
#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

#if defined(SKYDAR_DEVICE) && SKYDAR_PERF
#include "esp_heap_caps.h"
// Measure successful submissions on the producer task, never in the LCD ISR.
// The first completion anchors a window. Each later one adds a complete gap.
static void radar_perf(int64_t begin, int64_t done, unsigned interval_us) {
    static int64_t start, previous, total;
    static unsigned frames, peak, longest, slow;
    if (interval_us != 25000 || !previous) {
        start = previous = interval_us == 25000 ? done : 0;
        total = frames = peak = longest = slow = 0;
        return;
    }
    unsigned gap = (unsigned)(done - previous);
    unsigned render = (unsigned)(done - begin);
    previous = done;
    frames++;
    total += render;
    if (render > peak) peak = render;
    if (gap > longest) longest = gap;
    if (gap > 50000) slow++;
    int64_t elapsed = done - start;
    if (elapsed < 10000000) return;
    unsigned tenths = (unsigned)((frames * 10000000LL + elapsed/2) / elapsed);
    unsigned ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024;
    unsigned psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) / 1024;
    printf("SKYDAR PERF fps=%u.%u mean_us=%u peak_us=%u gap_us=%u gt50ms=%u ram_KiB=%u psram_KiB=%u\n",
           tenths/10, tenths%10, (unsigned)(total/frames), peak, longest, slow, ram, psram);
    start = done;
    total = frames = peak = longest = slow = 0;
}
#endif

static unsigned le16(const uint8_t *b) {
    return b[0] | ((unsigned)b[1] << 8);
}

static bool identify(i2c_master_bus_handle_t bus, uint8_t address) {
    esp_err_t ack = i2c_master_probe(bus, address, 100);
    printf("SKYDAR 0x%02x probe %s\n", address, esp_err_to_name(ack));
    if (ack != ESP_OK) return false;
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t dev;
    esp_err_t added = i2c_master_bus_add_device(bus, &cfg, &dev);
    if (added != ESP_OK) {
        printf("SKYDAR add device %s\n", esp_err_to_name(added));
        return false;
    }
    // Select the product ID register, then read ID, version and resolution.
    const uint8_t reg[] = {0x81, 0x40};
    uint8_t data[10];
    esp_err_t rc = i2c_master_transmit_receive(dev, reg, sizeof reg, data, sizeof data, 200);
    i2c_master_bus_rm_device(dev);
    if (rc != ESP_OK) {
        printf("SKYDAR ID read %s\n", esp_err_to_name(rc));
        return false;
    }
    printf("SKYDAR 0x%02x ID %02x %02x %02x %02x resolution %u x %u\n",
           address, data[0], data[1], data[2], data[3], le16(data+6), le16(data+8));
    return le16(data+6)==800 && le16(data+8)==480 && data[0]=='9' && data[1]=='1' && data[2]=='1';
}

static void delay_ms(unsigned ms) {
    vTaskDelay(pdMS_TO_TICKS(ms) + 1);
}

// Hold INT low while releasing reset to request address 0x5d.
// Open drain avoids actively driving either line high.
static void reset_touch(void) {
    gpio_set_level(38, 0);
    gpio_set_direction(38, GPIO_MODE_INPUT_OUTPUT_OD);
    delay_ms(25);
    gpio_set_level(18, 0);
    gpio_set_direction(18, GPIO_MODE_INPUT_OUTPUT_OD);
    delay_ms(2);
    gpio_set_pull_mode(38, GPIO_PULLUP_ONLY);
    gpio_set_level(38, 1);
    delay_ms(65);
    gpio_set_direction(18, GPIO_MODE_INPUT);
    delay_ms(100);
    printf("SKYDAR released RST=%d INT=%d\n", gpio_get_level(38), gpio_get_level(18));
}

typedef struct {
    i2c_master_bus_handle_t bus;
    i2c_master_dev_handle_t dev;
    bool down,cancel;
    int x,y,u,v;
    unsigned failures;
    int64_t retry;
} Touch;
typedef struct { int x,y,u,v; int64_t at; } Gesture;

static bool poll_touch(Touch *t,int64_t now,Gesture *out) {
    if(now<t->retry) return false;
    const uint8_t reg[]={0x81,0x4e}, clear[]={0x81,0x4e,0};
    uint8_t data[6];
    esp_err_t rc=i2c_master_transmit_receive(t->dev,reg,sizeof reg,data,sizeof data,100);
    if(rc==ESP_OK && (data[0]&0x80))
        rc=i2c_master_transmit(t->dev,clear,sizeof clear,100);
    if(rc!=ESP_OK) {
#ifdef SKYDAR_DEVICE
        atomic_fetch_add_explicit(&touch_errors,1,memory_order_relaxed);
#endif
        t->down=false;
        t->cancel=true;
        if(++t->failures==3) {
            i2c_master_bus_reset(t->bus);
            reset_touch();
            t->failures=0;
        }
        t->retry=esp_timer_get_time()+100000;
        return false;
    }
    t->failures=0;
    if(!(data[0]&0x80)) return false;
    unsigned count=data[0]&15;
    if(!count) {
        bool deliver=t->down && !t->cancel;
        t->down=t->cancel=false;
        if(deliver) *out=(Gesture){t->x,t->y,t->u,t->v,esp_timer_get_time()};
        return deliver;
    }
    if(count!=1 || t->cancel) { t->cancel=true; return false; }
    t->u=le16(data+2); t->v=le16(data+4);
    if(t->u>=800 || t->v>=480) { t->cancel=true; return false; }
    if(!t->down) { t->x=t->u; t->y=t->v; t->down=true; }
    return false;
}

#ifdef SKYDAR_DEVICE
#include "freertos/queue.h"
static QueueHandle_t releases;
void panel_wake(void);
void panel_wait(void);
static void touch_worker(void *arg) {
    Touch *t=arg;
    for(;;) {
        Gesture g;
        if(poll_touch(t,esp_timer_get_time(),&g) && xQueueSend(releases,&g,0)==pdTRUE)
            panel_wake();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
static bool take_release(Gesture *g) {
    while(xQueueReceive(releases,g,0)==pdTRUE) {
        if(esp_timer_get_time()-g->at<=250000) return true;
    }
    return false;
}
#endif

static esp_err_t track(i2c_master_bus_handle_t bus) {
    i2c_device_config_t cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x5d, .scl_speed_hz = 100000};
    i2c_master_dev_handle_t dev;
    esp_err_t rc = i2c_master_bus_add_device(bus, &cfg, &dev);
    if (rc != ESP_OK) return rc;
    static Touch touch;
    touch=(Touch){.bus=bus,.dev=dev};
    int64_t start=esp_timer_get_time(), next=start;
#ifdef SKYDAR_DEVICE
    releases=xQueueCreate(4,sizeof(Gesture));
    bool separate=releases && xTaskCreatePinnedToCore(touch_worker,"gt911",4096,&touch,5,NULL,0)==pdPASS;
    if(!separate) puts("SKYDAR touch fallback");
    int64_t poll_at=0;
    const int64_t end=INT64_MAX;
#else
    const int64_t end=start+180000000;
#endif
    while(esp_timer_get_time()<end) {
        Gesture g;
#ifdef SKYDAR_DEVICE
        bool released=false;
        if(separate) released=take_release(&g);
        else if(esp_timer_get_time()>=poll_at) {
            released=poll_touch(&touch,esp_timer_get_time(),&g);
            poll_at=esp_timer_get_time()+10000;
        }
#else
        delay_ms(10);
        bool released=poll_touch(&touch,esp_timer_get_time(),&g);
#endif
        if(released) { release_touch(g.x,g.y,g.u,g.v); next=0; }
        int64_t now=esp_timer_get_time();
        if(now>=next && present((unsigned)((now-start)/1000))) {
#ifdef SKYDAR_DEVICE
            unsigned interval=frame_interval_us();
            next=interval==25000 ? now : now+interval;
            radar_sample(interval==25000,(unsigned)now,(unsigned)esp_timer_get_time(),radar_repeats(),
                         atomic_load_explicit(&touch_errors,memory_order_relaxed),separate);
#if SKYDAR_PERF
            radar_perf(now,esp_timer_get_time(),interval);
#endif
#else
            next=now+150000;
#endif
        }
#ifdef SKYDAR_DEVICE
        if(separate) panel_wait();
        else delay_ms(2);
#endif
    }
    return ESP_OK;
}

void app_main(void) {
    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = 19, .scl_io_num = 20,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    esp_err_t rc = i2c_new_master_bus(&cfg, &bus);
    delay_ms(1000);
    if (rc != ESP_OK) {
        printf("SKYDAR I2C setup failed %s\n", esp_err_to_name(rc));
        return;
    }
    reset_touch();
    if (!identify(bus, 0x5d)) {
        puts("SKYDAR failed touch identity check, RGB skipped");
        return;
    }
#ifdef SKYDAR_DEVICE
    device_init();
#endif
    rc = start_rgb();
    if (rc == ESP_OK) {
#ifdef SKYDAR_DEVICE
        display_ready();
#else
        puts("SKYDAR simulated station running for 180 seconds. Tap aircraft or swipe.");
        fflush(stdout);
#endif
        rc = track(bus);
    }
    if (rc != ESP_OK) printf("SKYDAR failed %s\n", esp_err_to_name(rc));
    else puts("SKYDAR complete");
    fflush(stdout);
}

