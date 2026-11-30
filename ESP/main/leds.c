#include "leds.h"
#include "logger.h"
#include "utils.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

esp_err_t leds_set(gpio_num_t pin, bool on) {
    return gpio_set_level(pin, on);
}

esp_err_t leds_off(void) {
    ESP_RETURN_ON_ERR(leds_set(PIN_LED_WHITE, false));
    ESP_RETURN_ON_ERR(leds_set(PIN_LED_GREEN, false));
    ESP_RETURN_ON_ERR(leds_set(PIN_LED_YELLOW, false));
    return leds_set(PIN_LED_RED, false);
}

esp_err_t flash(gpio_num_t pin, int on_ms, int off_ms) {
    ESP_RETURN_ON_ERR(leds_set(pin, true));
    vTaskDelay(pdMS_TO_TICKS(on_ms));
    ESP_RETURN_ON_ERR(leds_set(pin, false));
    if (off_ms > 0) {
        vTaskDelay(pdMS_TO_TICKS(off_ms));
    }
    return ESP_OK;
}

void leds_init(void) {
    logger_log(LEDS, "Initializing LEDs");
    ESP_ERROR_CHECK(reset_pin(PIN_LED_WHITE, 0, true));
    ESP_ERROR_CHECK(reset_pin(PIN_LED_GREEN, 0, true));
    ESP_ERROR_CHECK(reset_pin(PIN_LED_YELLOW, 0, true));
    ESP_ERROR_CHECK(reset_pin(PIN_LED_RED, 0, true));
    logger_log(LEDS, "Initialization complete");
}
