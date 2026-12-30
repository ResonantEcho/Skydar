#include "preferences.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include "driver/ledc.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace prefs {
namespace {
bool digit(char c) { return c >= '0' && c <= '9'; }
bool letter(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

bool coordinate(const char*& p, double limit) {
    while (*p == ' ') ++p;
    const char* start = p;
    if (*p == '+' || *p == '-') ++p;
    if (!digit(*p)) return false;
    while (digit(*p)) ++p;
    if (*p == '.') {
        ++p;
        if (!digit(*p)) return false;
        while (digit(*p)) ++p;
    }
    char* end;
    double value = std::strtod(start, &end);
    if (end != p || value < -limit || value > limit) return false;
    while (*p == ' ') ++p;
    return true;
}

bool valid(const Values& v) {
    return v.brightness >= 1 && v.brightness <= 100 &&
        (v.range == 25 || v.range == 50 || v.range == 100) &&
        (v.timeout == 0 || v.timeout == 30 || v.timeout == 60 || v.timeout == 300) &&
        (!v.location[0] || validLocation(v.location));
}

// Versioned, fixed-width encoding avoids persisting compiler padding and invalid bool values.
struct Record {
    uint8_t version, brightness, range, timeoutLo, timeoutHi, flags;
    char location[65];
};
static_assert(sizeof(Record) == 71);
constexpr char key[] = "display";
constexpr char ns[] = "prefs";

bool setupPwm(uint32_t duty) {
    ledc_timer_config_t timer{};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.timer_num = LEDC_TIMER_0;
    timer.duty_resolution = LEDC_TIMER_10_BIT;
    timer.freq_hz = 5000;
    timer.clk_cfg = LEDC_AUTO_CLK;
    if (ledc_timer_config(&timer) != ESP_OK) return false;
    ledc_channel_config_t channel{};
    channel.gpio_num = 2;
    channel.speed_mode = LEDC_LOW_SPEED_MODE;
    channel.channel = LEDC_CHANNEL_0;
    channel.timer_sel = LEDC_TIMER_0;
    channel.duty = duty;
    return ledc_channel_config(&channel) == ESP_OK;
}
}

bool validLocation(const char* text) {
    if (!text || !*text || strnlen(text, 65) > 64) return false;
    if (std::strlen(text) == 5 && std::strspn(text, "0123456789") == 5)
        return std::strcmp(text, "00000") != 0;
    const char* p = text;
    while (*p == ' ') ++p;
    if (letter(*p)) {
        for (; *p; ++p)
            if (!letter(*p) && !digit(*p) && !std::strchr(" .,'-", *p)) return false;
        return true;
    }
    if (!coordinate(p, 90) || *p != ',') return false;
    ++p;
    return coordinate(p, 180) && !*p;
}

Values load() {
    nvs_handle_t handle;
    if (nvs_flash_init() != ESP_OK || nvs_open(ns, NVS_READONLY, &handle) != ESP_OK)
        return {};
    Record r{};
    size_t bytes = sizeof r;
    esp_err_t rc = nvs_get_blob(handle, key, &r, &bytes);
    // Older records cannot distinguish the old default from an explicit 50.
    // Keep the original blob format readable by the rollback firmware.
    uint8_t explicitRange=0;
    const bool modern=nvs_get_u8(handle,"range_set",&explicitRange)==ESP_OK && explicitRange==1;
    nvs_close(handle);
    if (rc != ESP_OK || bytes != sizeof r || r.version != 1 || r.flags > 7 ||
        r.location[64] != 0) return {};
    Values v;
    v.brightness = r.brightness;
    v.range = !modern && r.range==50 ? 25 : r.range;
    v.timeout = r.timeoutLo + 256 * r.timeoutHi;
    v.night = r.flags & 1;
    v.celsius = r.flags & 2;
    v.metricWind = r.flags & 4;
    std::memcpy(v.location, r.location, sizeof v.location);
    return valid(v) ? v : Values{};
}

bool save(const Values& v) {
    if (!valid(v)) return false;
    Record r{};
    r.version = 1;
    r.brightness = v.brightness;
    r.range = v.range;
    r.timeoutLo = v.timeout & 255;
    r.timeoutHi = v.timeout >> 8;
    r.flags = v.night | (v.celsius << 1) | (v.metricWind << 2);
    std::memcpy(r.location, v.location, std::strlen(v.location));
    nvs_handle_t handle;
    if (nvs_open(ns, NVS_READWRITE, &handle) != ESP_OK) return false;
    bool ok = nvs_set_blob(handle, key, &r, sizeof r) == ESP_OK &&
        nvs_set_u8(handle,"range_set",1)==ESP_OK && nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
}

bool reset() {
    nvs_handle_t handle;
    if (nvs_open(ns, NVS_READWRITE, &handle) != ESP_OK) return false;
    esp_err_t rc = nvs_erase_key(handle, key);
    esp_err_t marker=nvs_erase_key(handle,"range_set");
    bool ok = (rc==ESP_OK || rc==ESP_ERR_NVS_NOT_FOUND) &&
        (marker==ESP_OK || marker==ESP_ERR_NVS_NOT_FOUND) && nvs_commit(handle)==ESP_OK;
    nvs_close(handle);
    return ok;
}

// Called from the UI task only. Zero is a temporary sleep state, never a saved brightness.
void backlight(int percent) {
    static int applied = -1;
    static bool ready = false;
    percent = std::clamp(percent, 0, 100);
    if (percent == applied) return;
    uint32_t duty = (percent * 1023 + 50) / 100;
    if (!ready) {
        ready = setupPwm(duty);
        if (!ready) return;
    } else if (ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty, 0) != ESP_OK) {
        return;
    }
    applied = percent;
}
}
