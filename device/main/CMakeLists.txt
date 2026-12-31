idf_component_register(SRCS "../../hosyond/main/main.c" "../../hosyond/main/panel.c"
    "weather_tiles.S" "feeds.cpp" "aircraft.cpp" "location.cpp" "weather_feed.cpp" "settings.cpp" "wifi.cpp" "preferences.cpp"
    INCLUDE_DIRS "." "../../hosyond/main" "../../p4/main" "../../skydar"
    PRIV_REQUIRES lv_core esp_app_format esp_lcd esp_timer esp_driver_i2c esp_driver_gpio esp_psram
        esp_http_client json mbedtls esp_wifi esp_netif esp_event nvs_flash esp_driver_ledc)
target_compile_definitions(${COMPONENT_LIB} PRIVATE SKYDAR_DEVICE=1 SKYDAR_LVGL=1)

