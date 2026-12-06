idf_component_register(SRCS "main.cpp" "can_service.cpp" "xl2515.cpp" "web_service.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_gpio esp_driver_spi esp_driver_twai esp_wifi esp_event esp_netif
             esp_http_server app_update nvs_flash json mbedtls esp_timer esp_system bootloader_support)
