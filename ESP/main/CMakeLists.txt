idf_component_register(
    SRCS "demo.c" "utils.c" "logger.c" "bitstream.c" "main.c" "spi.c" "leds.c" "temp_sensor.c" "qma6100p.c" "touch_sensor.c"
    INCLUDE_DIRS "."
    EMBED_FILES "../../bitstreams/processor.bin"
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_tsens esp_driver_uart spi_flash esp_timer bootloader_support nvs_flash bt esp_driver_touch_sens
)
