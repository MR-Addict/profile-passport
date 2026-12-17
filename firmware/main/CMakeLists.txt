idf_component_register(
    SRCS "main.c" "radio.c" "sound.c" "ota.c" "../../shared/badge.cpp"
    INCLUDE_DIRS "." "../../shared"
    PRIV_REQUIRES bsp esp_timer esp_lcd esp_driver_spi esp_hw_support bt nvs_flash
                 app_update esp_wifi esp_http_server esp_netif esp_event esp_pm
)
# Optimize the strip renderer independently of the C drivers and BLE stack.
target_compile_options(${COMPONENT_LIB} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-O2>")
target_compile_definitions(${COMPONENT_LIB} PRIVATE CAEL_LCD_WIRE_ORDER=1)
