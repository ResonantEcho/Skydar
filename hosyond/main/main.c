// Shared Hosyond station driver. Device mode runs until reset.
#include <stdbool.h>
#ifdef SKYDAR_DEVICE
void device_init(void);
void display_ready(void);
unsigned frame_interval_us(void);
unsigned radar_repeats(void);
void radar_sample(bool radar,unsigned start,unsigned end,unsigned repeated);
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

static esp_err_t track(i2c_master_bus_handle_t bus) {
    i2c_device_config_t cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x5d, .scl_speed_hz = 100000};
    i2c_master_dev_handle_t dev;
    esp_err_t rc = i2c_master_bus_add_device(bus, &cfg, &dev);
    if (rc != ESP_OK) return rc;
    const uint8_t reg[] = {0x81, 0x4e};
    const uint8_t clear[] = {0x81, 0x4e, 0};
    bool down = false;
    int x=0,y=0,u=0,v=0;
    int64_t start = esp_timer_get_time(), next=start;
#ifdef SKYDAR_DEVICE
    const int64_t end=INT64_MAX;
#else
    const int64_t end=start+180000000;
#endif
    bool cancel=false;
    unsigned failures=0;
    int64_t retry=0;
    while (esp_timer_get_time() < end) {
#ifdef SKYDAR_DEVICE
        // Keep touch polling independent of LCD buffer availability.
        static int64_t poll_at;
        delay_ms(2);
#else
        delay_ms(10);
#endif
        int64_t now=esp_timer_get_time();
        if(now>=next && present((unsigned)((now-start)/1000))) {
#ifdef SKYDAR_DEVICE
            unsigned interval=frame_interval_us();
            // The LCD releases the next radar buffer at the scan boundary.
            next=interval==25000 ? now : now+interval;
            radar_sample(interval==25000,(unsigned)now,(unsigned)esp_timer_get_time(),radar_repeats());
#if SKYDAR_PERF
            radar_perf(now,esp_timer_get_time(),interval);
#endif
#else
            next=now+150000;
#endif
        }
#ifdef SKYDAR_DEVICE
        if(now<poll_at) continue;
        poll_at=now+10000;
#endif
        if(now<retry) continue;
        uint8_t data[6];
        rc = i2c_master_transmit_receive(dev, reg, sizeof reg, data, sizeof data, 100);
        if (rc==ESP_OK && (data[0]&0x80))
            rc=i2c_master_transmit(dev,clear,sizeof clear,100);
        if (rc!=ESP_OK) {
            // Drop interrupted gestures. Display refresh continues between retries.
            down=false;
            cancel=true;
            if (++failures==3) {
                i2c_master_bus_reset(bus);
                reset_touch();
                failures=0;
            }
            retry=esp_timer_get_time()+100000;
            continue;
        }
        failures=0;
        if (!(data[0] & 0x80)) continue;
        unsigned count = data[0] & 15;
        if (count==0) {
            if(down && !cancel) {release_touch(x,y,u,v); next=0;}
            down=false;
            cancel=false;
        } else if(count==1 && !cancel) {
            u=le16(data+2); v=le16(data+4);
            if(u>=800 || v>=480) {cancel=true; continue;}
            if(!down) {x=u; y=v; down=true;}
        } else cancel=true;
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

