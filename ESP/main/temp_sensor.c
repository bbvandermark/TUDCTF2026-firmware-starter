#include "temp_sensor.h"
#include "logger.h"

#include <stddef.h>

#include "driver/temperature_sensor.h"
#include "esp_check.h"

static temperature_sensor_handle_t temp_sensor;

void setup_temp_sensor(void) {
    logger_log(TEMP_SENSOR, "Initializing temperature sensor");
    const temperature_sensor_config_t config =
        TEMPERATURE_SENSOR_CONFIG_DEFAULT(20, 100);
    ESP_ERROR_CHECK(temperature_sensor_install(&config, &temp_sensor));
    ESP_ERROR_CHECK(temperature_sensor_enable(temp_sensor));
    logger_log(TEMP_SENSOR, "Initialization complete");
}

esp_err_t read_temp(int *temperature) {
    if (temperature == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    float reading;
    esp_err_t error = temperature_sensor_get_celsius(temp_sensor, &reading);
    if (error != ESP_OK) {
        return error;
    }
    *temperature = (int)reading;
    return ESP_OK;
}
