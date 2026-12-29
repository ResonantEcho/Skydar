idf_component_register(SRCS "../../hosyond/main/main.c" "../../hosyond/main/panel.c"
    "settings.cpp" "wifi.cpp" "preferences.cpp"
    INCLUDE_DIRS "." "../../hosyond/main" "../../p4/main" "../../skydar"
    PRIV_REQUIRES esp_app_format esp_lcd esp_timer esp_driver_i2c esp_driver_gpio esp_psram
        esp_wifi esp_netif esp_event nvs_flash esp_driver_ledc)
target_compile_definitions(${COMPONENT_LIB} PRIVATE SKYDAR_DEVICE=1)
