idf_component_register(SRCS "main.c" "panel.c" "ui.cpp"
    INCLUDE_DIRS "." "../../p4/main" "../../skydar"
    PRIV_REQUIRES esp_lcd esp_timer esp_driver_i2c esp_driver_gpio esp_psram)
