#pragma once
// app_main owns LVGL on the CrowPanel. Waveshare uses a BSP-managed task.
extern "C" bool start_panel();
extern "C" void run_panel();
inline bool lock_panel() { return true; }
inline void unlock_panel() {}
#include "conditions.h"
#define SKYDAR_CROW 1
bool station_start(const char*,const char*);
bool station_read(skydar::Conditions&);
