#include "esp_system.h"
#include "esp_flash.h"
#include "esp_mac.h"
#include "nvs_flash.h"

#include "spi.h"
#include "demo.h"
#include "bitstream.h"
#include "leds.h"
#include "touch_sensor.h"
#include "temp_sensor.h"
#include "qma6100p.h"

extern const char bitstream_start[] asm("_binary_processor_bin_start");
extern const char bitstream_end[] asm("_binary_processor_bin_end");

static void init(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }
    touch_sensor_init();
    leds_init();
    setup_temp_sensor();
    qma6100p_init();
    bitstream_init();
    ESP_ERROR_CHECK(upload((char *)bitstream_start, bitstream_end - bitstream_start));
    spi_init();
}

void app_main(void)
{
    init();
    run_led_demo();
}
