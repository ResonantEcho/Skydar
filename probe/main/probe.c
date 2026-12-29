// Hosyond candidate ES3C50P. No flash access, RGB, or backlight drive.
#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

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
    return data[0]=='9' && data[1]=='1' && data[2]=='1';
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

static bool check_touch(i2c_master_bus_handle_t bus) {
    printf("SKYDAR SDA=%d SCL=%d\n", gpio_get_level(19), gpio_get_level(20));
    return identify(bus, 0x5d) || identify(bus, 0x14);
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
    puts("SKYDAR v2 initial");
    bool found = check_touch(bus);
    if (!found) {
        puts("SKYDAR resetting touch");
        reset_touch();
        found = check_touch(bus);
    }
    if (!found && gpio_get_level(19) && gpio_get_level(20)) {
        // Address phase only. No commands to unknown devices.
        for (unsigned addr=8; addr<0x78; ++addr) {
            esp_err_t result = i2c_master_probe(bus, addr, 30);
            if (result == ESP_OK) printf("SKYDAR ACK 0x%02x\n", addr);
            if (result == ESP_ERR_TIMEOUT) {
                puts("SKYDAR scan timeout");
                break;
            }
        }
    }
    puts(found ? "SKYDAR GT911 family detected" : "SKYDAR GT911 unconfirmed");
    fflush(stdout);
}
