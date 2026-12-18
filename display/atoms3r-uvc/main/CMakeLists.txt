idf_component_register(SRCS
                       "main.c"
                       "uvc_streamer.cpp"
                       "costume1.c"
                       PRIV_REQUIRES spi_flash
                       INCLUDE_DIRS ""
                       REQUIRES esp_netif esp_wifi nvs_flash mbedtls)


