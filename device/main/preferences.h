#pragma once

namespace prefs {
struct Values {
    int brightness = 75;
    int range = 25;
    int timeout = 0;
    bool night = false;
    bool celsius = false;
    bool metricWind = false;
    char location[65] = {};
};

Values load();
bool save(const Values& values);
bool reset();
void backlight(int percent);
bool validLocation(const char* text);
}

