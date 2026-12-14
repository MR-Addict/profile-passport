idf_component_register(
    SRCS "main.c" "radio.c" "sound.c" "../../shared/badge.cpp"
    INCLUDE_DIRS "." "../../shared"
    PRIV_REQUIRES bsp esp_timer esp_lcd esp_driver_spi esp_hw_support bt nvs_flash
)
