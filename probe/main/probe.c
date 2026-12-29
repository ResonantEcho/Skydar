// Hosyond candidate ES3C50P. No flash access, RGB, backlight or reset drive.
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

static unsigned le16(const uint8_t *b) {
    return b[0] | ((unsigned)b[1] << 8);
}

static bool identify(i2c_master_bus_handle_t bus, uint8_t address) {
    if (i2c_master_probe(bus, address, 100) != ESP_OK) return false;
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t dev;
    if (i2c_master_bus_add_device(bus, &cfg, &dev) != ESP_OK) return false;
    // Select the product ID register, then read ID, version and resolution.
    const uint8_t reg[] = {0x81, 0x40};
    uint8_t data[10];
    esp_err_t rc = i2c_master_transmit_receive(dev, reg, sizeof reg, data, sizeof data, 200);
    i2c_master_bus_rm_device(dev);
    if (rc != ESP_OK) return false;
    printf("SKYDAR 0x%02x ID %02x %02x %02x %02x resolution %u x %u\n",
           address, data[0], data[1], data[2], data[3], le16(data+6), le16(data+8));
    return data[0]=='9' && data[1]=='1' && data[2]=='1';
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
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(2000));
        if (rc != ESP_OK) {
            printf("SKYDAR I2C setup failed %d\n", (int)rc);
        } else if (identify(bus, 0x5d) || identify(bus, 0x14)) {
            puts("SKYDAR GT911 family detected");
        } else {
            puts("SKYDAR GT911 unconfirmed. Check wiring or reset state.");
        }
        fflush(stdout);
    }
}
