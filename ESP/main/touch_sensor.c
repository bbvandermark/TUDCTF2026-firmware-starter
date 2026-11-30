#include "driver/touch_sens.h"
#include "driver/touch_version_types.h"
#include "freertos/FreeRTOS.h"

#include "touch_sensor.h"
#include "logger.h"

static touch_sensor_handle_t touch_handle;
static touch_channel_handle_t channel_handle;

volatile uint64_t touch_sensor_latest_tick_count = 0;

static bool touch_on_active(
    touch_sensor_handle_t sens_handle,
    const touch_active_event_data_t *event,
    void *user_ctx)
{
    if (event->chan_id == TOUCH_CHANNEL) {
        touch_sensor_latest_tick_count = xTaskGetTickCountFromISR();
    }

    return false;
}

void touch_sensor_init(void) {
    logger_log(TOUCH_SENSOR, "Initializing touch sensor");
    touch_sensor_sample_config_t sample_cfg[] = {
        TOUCH_SENSOR_V2_DEFAULT_SAMPLE_CONFIG(
            500,
            TOUCH_VOLT_LIM_L_0V5,
            TOUCH_VOLT_LIM_H_2V2
        )
    };
    touch_sensor_config_t touch_cfg =
        TOUCH_SENSOR_DEFAULT_BASIC_CONFIG(1, sample_cfg);
    ESP_ERROR_CHECK(
        touch_sensor_new_controller(&touch_cfg, &touch_handle)
    );

    touch_channel_config_t channel_cfg = {
        .active_thresh = { TOUCH_THRESHOLD },
        .charge_speed = TOUCH_CHARGE_SPEED_7,
        .init_charge_volt = TOUCH_INIT_CHARGE_VOLT_DEFAULT,
    };
    ESP_ERROR_CHECK(
        touch_sensor_new_channel(
            touch_handle,
            TOUCH_CHANNEL,
            &channel_cfg,
            &channel_handle
        )
    );

    touch_event_callbacks_t callbacks = {
        .on_active = touch_on_active,
    };
    ESP_ERROR_CHECK(
        touch_sensor_register_callbacks(
            touch_handle,
            &callbacks,
            NULL
        )
    );
    
    ESP_ERROR_CHECK(touch_sensor_enable(touch_handle));
    ESP_ERROR_CHECK(
        touch_sensor_start_continuous_scanning(touch_handle)
    );
    logger_log(TOUCH_SENSOR, "Initialization complete");
}
